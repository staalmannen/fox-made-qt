/********************************************************************************
*                                                                               *
*                     D i a l o g   B o x    O b j e c t                        *
*                                                                               *
*********************************************************************************
* Copyright (C) 1998,2006 by Jeroen van der Zijp.   All Rights Reserved.        *
*********************************************************************************
* This library is free software; you can redistribute it and/or                 *
* modify it under the terms of the GNU Lesser General Public                    *
* License as published by the Free Software Foundation; either                  *
* version 2.1 of the License, or (at your option) any later version.            *
*                                                                               *
* This library is distributed in the hope that it will be useful,               *
* but WITHOUT ANY WARRANTY; without even the implied warranty of                *
* MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU             *
* Lesser General Public License for more details.                               *
*                                                                               *
* You should have received a copy of the GNU Lesser General Public              *
* License along with this library; if not, write to the Free Software           *
* Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA.    *
*********************************************************************************
* $Id: FXDialogBox.cpp,v 1.36 2006/01/22 17:58:22 fox Exp $                     *
********************************************************************************/
#include "xincs.h"
#include "fxver.h"
#include "fxdefs.h"
#include "FXHash.h"
#include "fxkeys.h"
#include "FXThread.h"
#include "FXStream.h"
#include "FXString.h"
#include "FXSize.h"
#include "FXPoint.h"
#include "FXRectangle.h"
#include "FXSettings.h"
#include "FXRegistry.h"
#include "FXApp.h"
#include "FXDialogBox.h"
/* fox-made-qt: file dialogs run as Qt's (see the end of this file) */
#include "fx.h"
#include <stdlib.h>
#include <mq_dialogs.h>

/*

  To do:
  - Iconified/normal
  - Unmap when main window unmapped
  - Transient For stuff
  - Place so that cursor over dialog
  - Hitting ESC will cancel out of the dialog
  - Hitting RETURN will localize the default button, and then send it a RETURN;
    Note that the default button is initially assigned, but whichever button
    has the focus will be the default button; default-ness moves between buttons.
  - We now have timeouts and chores as alternative ways to cancel the dialog.
    This reduces the amount of code needed to flash little popup dialogs on
    the screen to just a call to app->addTimeout() or app->addChore().
*/

using namespace FX;

/*******************************************************************************/

namespace FX {

// Map
FXDEFMAP(FXDialogBox) FXDialogBoxMap[]={
  FXMAPFUNC(SEL_KEYPRESS,0,FXDialogBox::onKeyPress),
  FXMAPFUNC(SEL_KEYRELEASE,0,FXDialogBox::onKeyRelease),
  FXMAPFUNC(SEL_CLOSE,0,FXDialogBox::onCmdCancel),
  FXMAPFUNC(SEL_COMMAND,FXDialogBox::ID_ACCEPT,FXDialogBox::onCmdAccept),
  FXMAPFUNC(SEL_CHORE,FXDialogBox::ID_CANCEL,FXDialogBox::onCmdCancel),
  FXMAPFUNC(SEL_TIMEOUT,FXDialogBox::ID_CANCEL,FXDialogBox::onCmdCancel),
  FXMAPFUNC(SEL_COMMAND,FXDialogBox::ID_CANCEL,FXDialogBox::onCmdCancel),
  };


// Object implementation
FXIMPLEMENT(FXDialogBox,FXTopWindow,FXDialogBoxMap,ARRAYNUMBER(FXDialogBoxMap))


// Contruct free floating dialog
FXDialogBox::FXDialogBox(FXApp* a,const FXString& name,FXuint opts,FXint x,FXint y,FXint w,FXint h,FXint pl,FXint pr,FXint pt,FXint pb,FXint hs,FXint vs):
  FXTopWindow(a,name,NULL,NULL,opts,x,y,w,h,pl,pr,pt,pb,hs,vs){
  }


// Contruct dialog which will stay on top of owner
FXDialogBox::FXDialogBox(FXWindow* owner,const FXString& name,FXuint opts,FXint x,FXint y,FXint w,FXint h,FXint pl,FXint pr,FXint pt,FXint pb,FXint hs,FXint vs):
  FXTopWindow(owner,name,NULL,NULL,opts,x,y,w,h,pl,pr,pt,pb,hs,vs){
  }


// Close dialog with an accept
long FXDialogBox::onCmdAccept(FXObject*,FXSelector,void*){
  getApp()->stopModal(this,TRUE);
  hide();
  return 1;
  }


// Close dialog with a cancel
long FXDialogBox::onCmdCancel(FXObject*,FXSelector,void*){
  getApp()->stopModal(this,FALSE);
  hide();
  return 1;
  }


// Keyboard press; handle escape to close the dialog
long FXDialogBox::onKeyPress(FXObject* sender,FXSelector sel,void* ptr){
  if(FXTopWindow::onKeyPress(sender,sel,ptr)) return 1;
  if(((FXEvent*)ptr)->code==KEY_Escape){
    handle(this,FXSEL(SEL_COMMAND,ID_CANCEL),NULL);
    return 1;
    }
  return 0;
  }


// Keyboard release; handle escape to close the dialog
long FXDialogBox::onKeyRelease(FXObject* sender,FXSelector sel,void* ptr){
  if(FXTopWindow::onKeyRelease(sender,sel,ptr)) return 1;
  if(((FXEvent*)ptr)->code==KEY_Escape){
    return 1;
    }
  return 0;
  }



// Execute dialog box modally; after creating the dialog and
// showing it on the screen, we call getApp()->refresh() to
// incur a GUI update pass over all the widgets; without an
// explicit call, the GUI update would only be scheduled after
// the message handler invoking this function would return.
/* fox-made-qt: an FXFileDialog runs as Qt's file dialog. Its settings
 * (title, mode, patterns, directory, file) are read from it before, and
 * the choice is put back into its file selector after, so the program
 * reads it as from FOX's own dialog. */

static FXWindow *fmq_find(FXWindow *w,const FXMetaClass *mc){
  for(FXWindow *c=w->getFirst(); c; c=c->getNext()){
    if(c->isMemberOf(mc)) return c;
    if(FXWindow *r=fmq_find(c,mc)) return r;
    }
  return NULL;
  }

/* FOX's "Name (*.c,*.h)" lines to Qt's "Name (*.c *.h);;..." */
static FXString fmq_qt_filters(const FXString& list){
  FXString out;
  for(FXint i=0; ; i++){
    FXString line=list.section('\n',i);
    if(line.empty()) break;
    FXint open=line.find('('),close=line.rfind(')');
    if(0<=open && open<close){
      FXString pats=line.mid(open+1,close-open-1);
      pats.substitute(',',' ');
      line=line.left(open+1)+pats+line.mid(close,line.length()-close);
      }
    else{
      line.substitute(',',' ');
      }
    if(!out.empty()) out.append(";;");
    out.append(line);
    }
  return out;
  }

static FXbool fmq_file_dialog(FXFileDialog *dlg,FXuint *result){
  if(!mq_use_qt_dialogs()) return FALSE;
  FXFileSelector *sel=(FXFileSelector*)fmq_find(dlg,FXMETACLASS(FXFileSelector));
  FXFileList *list=(FXFileList*)fmq_find(dlg,FXMETACLASS(FXFileList));
  if(!sel || !list) return FALSE;
  int mode;
  switch(dlg->getSelectMode()){
    case SELECTFILE_ANY: mode=MQ_FILE_SAVE; break;
    case SELECTFILE_MULTIPLE:
    case SELECTFILE_MULTIPLE_ALL: mode=MQ_FILE_OPEN_MANY; break;
    case SELECTFILE_DIRECTORY: mode=MQ_FILE_DIRECTORY; break;
    default: mode=MQ_FILE_OPEN; break;
    }
  if(dlg->showHiddenFiles()) mode|=MQ_FILE_SHOW_HIDDEN;
  FXString start=dlg->getFilename();
  if(start.empty() || mode==MQ_FILE_OPEN_MANY) start=dlg->getDirectory();
  FXString filters=fmq_qt_filters(dlg->getPatternList());
  int filter=dlg->getCurrentPattern();
  FXWindow *owner=dlg->getOwner();
  Window parent=(owner && owner->getShell()->id()) ? (Window)owner->getShell()->id() : 0;
  char *paths=mq_file_dialog((Display*)dlg->getApp()->getDisplay(),parent,mode,dlg->getTitle().text(),
                             start.text(),filters.empty()?NULL:filters.text(),&filter);
  if(!paths){ *result=FALSE; return TRUE; }
  if(!filters.empty()) dlg->setCurrentPattern(filter);
  if(mode==MQ_FILE_OPEN_MANY){
    /* the selection in its file list is what getFilename(s) read */
    FXString dir=FXPath::directory(paths);
    for(const char *p=paths; *p; p+=strlen(p)+1){
      if(FXPath::name(p)[0]=='.') dlg->showHiddenFiles(TRUE);
      }
    dlg->setDirectory(dir);
    list->killSelection();
    for(const char *p=paths; *p; p+=strlen(p)+1){
      FXint i=list->findItem(FXPath::name(p));
      if(0<=i) list->selectItem(i);
      }
    }
  else{
    dlg->setFilename(paths);
    }
  free(paths);
  *result=TRUE;
  return TRUE;
  }

FXuint FXDialogBox::execute(FXuint placement){
  FXuint result;
  if(isMemberOf(FXMETACLASS(FXFileDialog)) && fmq_file_dialog((FXFileDialog*)this,&result)) return result;
  create();
  show(placement);
  getApp()->refresh();
  return getApp()->runModalFor(this);
  }

}
