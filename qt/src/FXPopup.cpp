/********************************************************************************
*                                                                               *
*                     P o p u p   W i n d o w   O b j e c t                     *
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
* $Id: FXPopup.cpp,v 1.91.2.4 2007/03/08 01:51:52 fox Exp $                         *
********************************************************************************/
#include "xincs.h"
#include "fxver.h"
#include "fxdefs.h"
#include "fxpriv.h"
#include "fxkeys.h"
#include "FXHash.h"
#include "FXThread.h"
#include "FXStream.h"
#include "FXString.h"
#include "FXSize.h"
#include "FXPoint.h"
#include "FXRectangle.h"
#include "FXRegistry.h"
#include "FXApp.h"
#include "FXDCWindow.h"
#include "FXPopup.h"
#include "FXObjectList.h"
#include "FXList.h"
// fox-made-qt: menu panes run as Qt menus (motif-on-qt's mq_menus.h)
#include "FXMenuCaption.h"
#include "FXMenuCommand.h"
#include "FXMenuCheck.h"
#include "FXMenuRadio.h"
#include "FXMenuCascade.h"
#include "FXMenuSeparator.h"
#include "FXMenuTitle.h"
#include "FXLabel.h"
#include "FXOptionMenu.h"
#include "FXIcon.h"
#include <mq_menus.h>
#include <vector>

/*
  Notes:
  - FXPopup now supports stretchable children; this is useful when popups
    are displayed & forced to other size than default, e.g. for a ComboBox!
  - LAYOUT_FIX_xxx takes precedence over PACK_UNIFORM_xxx!!
  - Perhaps the grab owner could be equal to the owner?
  - Perhaps popup should resize when recalc() has been called!
  - Need to implement Mikael Aronssen's suggestion to make it easier to
    run FXPopup in a modal loop.  This shouls also return a code, just
    like FXDialogBox does.  Thus it becomes very straighforward to run
    a popup menu just to get a single choice value back.
  - Do not assume root window is at (0,0); multi-monitor machines may
    have secondary monitor anywhere relative to primary display.
*/


// Frame styles
#define FRAME_MASK        (FRAME_SUNKEN|FRAME_RAISED|FRAME_THICK)

using namespace FX;

/*******************************************************************************/

namespace FX {


// Map
FXDEFMAP(FXPopup) FXPopupMap[]={
  FXMAPFUNC(SEL_PAINT,0,FXPopup::onPaint),
  FXMAPFUNC(SEL_ENTER,0,FXPopup::onEnter),
  FXMAPFUNC(SEL_LEAVE,0,FXPopup::onLeave),
  FXMAPFUNC(SEL_MOTION,0,FXPopup::onMotion),
  FXMAPFUNC(SEL_MAP,0,FXPopup::onMap),
  FXMAPFUNC(SEL_FOCUS_NEXT,0,FXPopup::onDefault),
  FXMAPFUNC(SEL_FOCUS_PREV,0,FXPopup::onDefault),
  FXMAPFUNC(SEL_FOCUS_UP,0,FXPopup::onFocusUp),
  FXMAPFUNC(SEL_FOCUS_DOWN,0,FXPopup::onFocusDown),
  FXMAPFUNC(SEL_FOCUS_LEFT,0,FXPopup::onFocusLeft),
  FXMAPFUNC(SEL_FOCUS_RIGHT,0,FXPopup::onFocusRight),
  FXMAPFUNC(SEL_LEFTBUTTONPRESS,0,FXPopup::onButtonPress),
  FXMAPFUNC(SEL_LEFTBUTTONRELEASE,0,FXPopup::onButtonRelease),
  FXMAPFUNC(SEL_MIDDLEBUTTONPRESS,0,FXPopup::onButtonPress),
  FXMAPFUNC(SEL_MIDDLEBUTTONRELEASE,0,FXPopup::onButtonRelease),
  FXMAPFUNC(SEL_RIGHTBUTTONPRESS,0,FXPopup::onButtonPress),
  FXMAPFUNC(SEL_RIGHTBUTTONRELEASE,0,FXPopup::onButtonRelease),
  FXMAPFUNC(SEL_KEYPRESS,0,FXPopup::onKeyPress),
  FXMAPFUNC(SEL_KEYRELEASE,0,FXPopup::onKeyRelease),
  FXMAPFUNC(SEL_UNGRABBED,0,FXPopup::onUngrabbed),
  FXMAPFUNC(SEL_COMMAND,FXWindow::ID_UNPOST,FXPopup::onCmdUnpost),
  FXMAPFUNCS(SEL_COMMAND,FXPopup::ID_CHOICE,FXPopup::ID_CHOICE+999,FXPopup::onCmdChoice),
  };


// Object implementation
FXIMPLEMENT(FXPopup,FXShell,FXPopupMap,ARRAYNUMBER(FXPopupMap))


/*******************************************************************************/

// fox-made-qt: Qt menus for panes of menu items (commands, checks, radios,
// cascades, separators, captions) and option menus' options. Panes with
// other widgets in them stay FOX's.

// the mnemonic FOX took out of the label (hotoff), put back as '&'
struct FMQCaptionPeek : public FXMenuCaption { static FXint off(const FXMenuCaption *c){ return ((const FMQCaptionPeek*)c)->hotoff; } };
struct FMQLabelPeek : public FXLabel { static FXint off(const FXLabel *c){ return ((const FMQLabelPeek*)c)->hotoff; } };

static FXString fmq_label(const FXString& text,FXint hot){
  FXString r;
  for(FXint i=0; i<text.length(); i++){
    if(i==hot) r.append('&');
    if(text[i]=='&') r.append('&');
    r.append(text[i]);
    }
  return r;
  }

// a menu item's icon for Qt: FOX keeps only the X pixmap and its shape
// mask (the pixels are freed at create), so both are read back
struct FMQIconPeek : public FXIcon { static FXID shape_of(const FXIcon *i){ return ((const FMQIconPeek*)i)->shape; } };

static void fmq_set_icon(MqMenu *m,int id,FXIcon *ic){
  if(!ic || !ic->id() || ic->getWidth()<=0 || ic->getHeight()<=0) return;
  Display *dpy=(Display*)ic->getApp()->getDisplay();
  FXint w=ic->getWidth(),h=ic->getHeight();
  XImage *img=XGetImage(dpy,(Drawable)ic->id(),0,0,w,h,AllPlanes,ZPixmap);
  if(!img) return;
  FXID shape=FMQIconPeek::shape_of(ic);
  XImage *mask=shape ? XGetImage(dpy,(Drawable)shape,0,0,w,h,1,ZPixmap) : NULL;
  std::vector<unsigned int> argb((size_t)w*h);
  for(FXint y=0; y<h; y++){
    for(FXint x=0; x<w; x++){
      unsigned long p=XGetPixel(img,x,y);
      FXbool opaque=!mask || XGetPixel(mask,x,y)!=0;
      argb[(size_t)y*w+x]=opaque ? (0xff000000u|(unsigned int)(p&0xffffff)) : 0u;
      }
    }
  XDestroyImage(img);
  if(mask) XDestroyImage(mask);
  mq_menu_set_icon(m,id,&argb[0],w,h);
  }

// a combo box's or list box's drop-down: a pane holding only a list
static FXList* fmq_list_pane(FXWindow *pane){
  FXWindow *c=pane ? pane->getFirst() : NULL;
  while(c && !c->shown()) c=c->getNext();
  if(!c || !c->isMemberOf(FXMETACLASS(FXList))) return NULL;
  for(FXWindow *k=c->getNext(); k; k=k->getNext()) if(k->shown()) return NULL;
  return ((FXList*)c)->getNumItems()>0 ? (FXList*)c : NULL;
  }

static FXbool fmq_known(FXWindow *pane,FXint depth=0){
  if(!pane || depth>8) return FALSE;
  if(depth==0 && fmq_list_pane(pane)) return TRUE;
  FXint n=0;
  for(FXWindow *c=pane->getFirst(); c; c=c->getNext()){
    if(!c->shown()) continue;
    if(c->isMemberOf(FXMETACLASS(FXMenuCascade))){ if(!fmq_known(((FXMenuCascade*)c)->getMenu(),depth+1)) return FALSE; }
    else if(!c->isMemberOf(FXMETACLASS(FXMenuSeparator)) && !c->isMemberOf(FXMETACLASS(FXMenuCaption))
            && !c->isMemberOf(FXMETACLASS(FXOption))) return FALSE;
    n++;
    }
  return n>0;
  }

static void fmq_build(MqMenu *m,FXWindow *pane,std::vector<FXWindow*>& items){
  for(FXWindow *c=pane->getFirst(); c; c=c->getNext()){
    if(!c->shown()) continue;
    int fl=c->isEnabled() ? 0 : MQ_MENU_DISABLED;
    if(c->isMemberOf(FXMETACLASS(FXMenuSeparator))){
      mq_menu_add_separator(m);
      }
    else if(c->isMemberOf(FXMETACLASS(FXMenuCascade))){
      FXMenuCascade *k=(FXMenuCascade*)c;
      fmq_build(mq_menu_add_submenu(m,fmq_label(k->getText(),FMQCaptionPeek::off(k)).text(),fl),k->getMenu(),items);
      }
    else if(c->isMemberOf(FXMETACLASS(FXMenuCommand))){
      FXMenuCommand *k=(FXMenuCommand*)c;
      if(c->isMemberOf(FXMETACLASS(FXMenuCheck))){ fl|=MQ_MENU_CHECK; if(((FXMenuCheck*)c)->getCheck()==TRUE) fl|=MQ_MENU_CHECKED; }
      else if(c->isMemberOf(FXMETACLASS(FXMenuRadio))){ fl|=MQ_MENU_RADIO; if(((FXMenuRadio*)c)->getCheck()==TRUE) fl|=MQ_MENU_CHECKED; }
      FXString acc=k->getAccelText();
      mq_menu_add_item(m,fmq_label(k->getText(),FMQCaptionPeek::off(k)).text(),acc.empty()?NULL:acc.text(),fl,(int)items.size());
      fmq_set_icon(m,(int)items.size(),k->getIcon());
      items.push_back(c);
      }
    else if(c->isMemberOf(FXMETACLASS(FXOption))){
      FXOption *k=(FXOption*)c;
      mq_menu_add_item(m,fmq_label(k->getText(),FMQLabelPeek::off(k)).text(),NULL,fl,(int)items.size());
      fmq_set_icon(m,(int)items.size(),k->getIcon());
      items.push_back(c);
      }
    else if(c->isMemberOf(FXMETACLASS(FXMenuCaption))){
      mq_menu_add_title(m,((FXMenuCaption*)c)->getText().text());
      }
    }
  }

// what the chosen item does when clicked in FOX's own pane: unpost, then
// its command (checks toggle, radios turn on)
static void fmq_finish(FXPopup *pane,FXWindow *item){
  if(!item){ pane->handle(pane,FXSEL(SEL_COMMAND,FXWindow::ID_UNPOST),NULL); return; }
  FXObject *tgt=item->getTarget();
  FXSelector msg=item->getSelector();
  if(item->isMemberOf(FXMETACLASS(FXOption))){
    pane->handle(item,FXSEL(SEL_COMMAND,FXWindow::ID_UNPOST),item);
    if(tgt) tgt->tryHandle(item,FXSEL(SEL_COMMAND,msg),NULL);
    return;
    }
  pane->handle(item,FXSEL(SEL_COMMAND,FXWindow::ID_UNPOST),NULL);
  FXuval val=1;
  if(item->isMemberOf(FXMETACLASS(FXMenuCheck))){ FXMenuCheck *k=(FXMenuCheck*)item; k->setCheck(!k->getCheck()); val=k->getCheck(); }
  else if(item->isMemberOf(FXMETACLASS(FXMenuRadio))){ ((FXMenuRadio*)item)->setCheck(TRUE); }
  if(tgt) tgt->tryHandle(item,FXSEL(SEL_COMMAND,msg),(void*)val);
  }

// a list's drop-down as a Qt menu of its items, the current one checked; the
// choice goes to the list's target as FOX's own list sends it (SEL_COMMAND
// with the index: the combo box or list box takes the text and unposts)
static void fmq_run_list(FXPopup *pane,FXList *list,FXint x,FXint y,FXint w){
  MqMenu *m=mq_menu_new();
  FXint cur=list->getCurrentItem();
  for(FXint i=0; i<list->getNumItems(); i++){
    int fl=MQ_MENU_CHECK|(i==cur ? MQ_MENU_CHECKED : 0)|(list->isItemEnabled(i) ? 0 : MQ_MENU_DISABLED);
    mq_menu_add_item(m,list->getItemText(i).text(),NULL,fl,i);
    fmq_set_icon(m,i,list->getItemIcon(i));
    }
  pane->getApp()->repaint();
  int r=mq_menu_popup((Display*)pane->getApp()->getDisplay(),m,x,y,w>1?w:0,-1,NULL,0,-1);
  mq_menu_free(m);
  if(r>=0 && r<list->getNumItems()){
    list->setCurrentItem(r,FALSE);
    list->killSelection(FALSE);
    list->selectItem(r,FALSE);
    if(list->getTarget()) list->getTarget()->tryHandle(list,FXSEL(SEL_COMMAND,list->getSelector()),(void*)(FXival)r);
    if(pane->shown()) fmq_finish(pane,NULL);
    return;
    }
  fmq_finish(pane,NULL);
  }

static void fmq_run(FXPopup *pane,FXWindow *grabto,FXint x,FXint y,FXint w){
  if(FXList *list=fmq_list_pane(pane)){ fmq_run_list(pane,list,x,y,w); return; }
  std::vector<FXWindow*> items;
  MqMenu *m=mq_menu_new();
  fmq_build(m,pane,items);
  // an option menu puts its current option over itself
  FXint at=-1;
  if(grabto && grabto->isMemberOf(FXMETACLASS(FXOptionMenu))){
    FXOption *cur=((FXOptionMenu*)grabto)->getCurrent();
    for(size_t i=0; i<items.size(); i++) if(items[i]==cur) at=(FXint)i;
    grabto->translateCoordinatesTo(x,y,grabto->getRoot(),0,0);
    w=grabto->getWidth();
    }
  // a menu bar's titles, to move on to the next one
  std::vector<FXWindow*> titles;
  std::vector<MqMenuZone> zones;
  FXint cur=-1;
  if(grabto && !grabto->isMemberOf(FXMETACLASS(FXOptionMenu))){
    for(FXWindow *c=grabto->getFirst(); c; c=c->getNext()){
      if(!c->shown() || !c->isMemberOf(FXMETACLASS(FXMenuTitle))) continue;
      MqMenuZone z;
      c->translateCoordinatesTo(z.x,z.y,c->getRoot(),0,0);
      z.width=c->getWidth(); z.height=c->getHeight();
      if(((FXMenuTitle*)c)->getMenu()==pane) cur=(FXint)titles.size();
      titles.push_back(c); zones.push_back(z);
      }
    if(cur<0){ titles.clear(); zones.clear(); }
    // the title has the menu bar's focus, as after FOX's click or Alt key:
    // the bar's unpost works through it (killFocus)
    else if(grabto->getFocus()!=titles[cur]) titles[cur]->setFocus();
    }
  pane->getApp()->repaint();   // FOX paints nothing while the menu runs: titles' states first
  int r=mq_menu_popup((Display*)pane->getApp()->getDisplay(),m,x,y,w>1?w:0,at,
                      zones.empty()?NULL:&zones[0],(int)zones.size(),cur);
  mq_menu_free(m);
  if(r>=0 && r<(int)items.size()){ fmq_finish(pane,items[r]); return; }
  fmq_finish(pane,NULL);
  FXint n=(FXint)titles.size(),next=-1;
  if(n && MQ_MENU_IS_ZONE(r)) next=MQ_MENU_ZONE_INDEX(r);
  else if(n && r==MQ_MENU_LEFT) next=(cur+n-1)%n;
  else if(n && r==MQ_MENU_RIGHT) next=(cur+1)%n;
  if(next>=0 && next<n){
    titles[next]->setFocus();
    titles[next]->handle(titles[next],FXSEL(SEL_COMMAND,FXWindow::ID_POST),NULL);
    }
  }

// A pane posted by a menu title, menu button or option menu runs after
// the posting has finished (they grab and highlight after popup returns,
// and the unpost has to come after that); a context menu (no owner, often
// on the stack of a runModalWhileShown caller) runs at once.
class FMQMenuRun : public FXObject {
  FXDECLARE(FMQMenuRun)
public:
  FXPopup *pane;
  FXWindow *grabto;
  FXint x,y,w;
  FXbool pending;
  FMQMenuRun():pane(NULL),grabto(NULL),x(0),y(0),w(0),pending(FALSE){}
  long onChore(FXObject*,FXSelector,void*){
    pending=FALSE;
    if(pane) fmq_run(pane,grabto,x,y,w);
    return 1;
    }
  enum { ID_RUN=1 };
  };

FXDEFMAP(FMQMenuRun) FMQMenuRunMap[]={
  FXMAPFUNC(SEL_CHORE,FMQMenuRun::ID_RUN,FMQMenuRun::onChore),
  };
FXIMPLEMENT(FMQMenuRun,FXObject,FMQMenuRunMap,ARRAYNUMBER(FMQMenuRunMap))

static void fmq_popup(FXPopup *pane,FXWindow *grabto,FXint x,FXint y,FXint w){
  if(!grabto){ fmq_run(pane,NULL,x,y,w); return; }
  static FMQMenuRun run;
  if(run.pending) return;
  run.pane=pane; run.grabto=grabto; run.x=x; run.y=y; run.w=w; run.pending=TRUE;
  pane->getApp()->addChore(&run,FMQMenuRun::ID_RUN);
  }



// Deserialization
FXPopup::FXPopup():prevActive(NULL),nextActive(NULL){
  }


// Transient window used for popups
FXPopup::FXPopup(FXWindow* owner,FXuint opts,FXint x,FXint y,FXint w,FXint h):
  FXShell(owner,opts,x,y,w,h),prevActive(NULL),nextActive(NULL){
  defaultCursor=getApp()->getDefaultCursor(DEF_RARROW_CURSOR);
  dragCursor=getApp()->getDefaultCursor(DEF_RARROW_CURSOR);
  flags|=FLAG_ENABLED;
  grabowner=NULL;
  baseColor=getApp()->getBaseColor();
  hiliteColor=getApp()->getHiliteColor();
  shadowColor=getApp()->getShadowColor();
  borderColor=getApp()->getBorderColor();
  border=(options&FRAME_THICK)?2:(options&(FRAME_SUNKEN|FRAME_RAISED))?1:0;
  }


// Popups do override-redirect
bool FXPopup::doesOverrideRedirect() const {
  return true;
  }


// Popups do save-unders
bool FXPopup::doesSaveUnder() const {
  return true;
  }


#ifdef WIN32

const char* FXPopup::GetClass() const { return "FXPopup"; }

#endif


// Setting focus causes keyboard grab, because all keyboard
// events need to be reported to the active popup.
void FXPopup::setFocus(){
  FXShell::setFocus();
  //grabKeyboard();
  }


// Killing the focus should revert the keyboard grab to the
// previously active popup, or release the keyboard grab
void FXPopup::killFocus(){
  FXShell::killFocus();
  //if(prevActive){
  //  prevActive->setFocus();
  //  }
  //else{
  //  ungrabKeyboard();
  //  }
  }


// Get owner; if it has none, it's owned by itself
FXWindow* FXPopup::getGrabOwner() const {
  return grabowner ? grabowner : (FXWindow*)this;
  }


// Get width
FXint FXPopup::getDefaultWidth(){
  register FXWindow* child;
  register FXint w,wmax,wcum;
  register FXuint hints;
  wmax=wcum=0;
  for(child=getFirst(); child; child=child->getNext()){
    if(child->shown()){
      hints=child->getLayoutHints();
      if(hints&LAYOUT_FIX_WIDTH) w=child->getWidth();
      else w=child->getDefaultWidth();
      if(wmax<w) wmax=w;
      }
    }
  for(child=getFirst(); child; child=child->getNext()){
    if(child->shown()){
      hints=child->getLayoutHints();
      if(hints&LAYOUT_FIX_WIDTH) w=child->getWidth();
      else if(options&PACK_UNIFORM_WIDTH) w=wmax;
      else w=child->getDefaultWidth();
      wcum+=w;
      }
    }
  if(!(options&POPUP_HORIZONTAL)) wcum=wmax;
  return wcum+(border<<1);
  }


// Get height
FXint FXPopup::getDefaultHeight(){
  register FXWindow* child;
  register FXint h,hmax,hcum;
  register FXuint hints;
  hmax=hcum=0;
  for(child=getFirst(); child; child=child->getNext()){
    if(child->shown()){
      hints=child->getLayoutHints();
      if(hints&LAYOUT_FIX_HEIGHT) h=child->getHeight();
      else h=child->getDefaultHeight();
      if(hmax<h) hmax=h;
      }
    }
  for(child=getFirst(); child; child=child->getNext()){
    if(child->shown()){
      hints=child->getLayoutHints();
      if(hints&LAYOUT_FIX_HEIGHT) h=child->getHeight();
      else if(options&PACK_UNIFORM_HEIGHT) h=hmax;
      else h=child->getDefaultHeight();
      hcum+=h;
      }
    }
  if(options&POPUP_HORIZONTAL) hcum=hmax;
  return hcum+(border<<1);
  }


// Recalculate layout
void FXPopup::layout(){
  register FXWindow *child;
  register FXint w,h,x,y,remain,t;
  register FXuint hints;
  register FXint sumexpand=0;
  register FXint numexpand=0;
  register FXint mw=0;
  register FXint mh=0;
  register FXint e=0;

  // Horizontal
  if(options&POPUP_HORIZONTAL){

    // Get maximum size if uniform packed
    if(options&PACK_UNIFORM_WIDTH) mw=maxChildWidth();

    // Space available
    remain=width-(border<<1);

    // Find number of paddable children and total space remaining
    for(child=getFirst(); child; child=child->getNext()){
      if(child->shown()){
        hints=child->getLayoutHints();
        if(hints&LAYOUT_FIX_WIDTH) w=child->getWidth();
        else if(options&PACK_UNIFORM_WIDTH) w=mw;
        else w=child->getDefaultWidth();
        FXASSERT(w>=0);
        if((hints&LAYOUT_FILL_X) && !(hints&LAYOUT_FIX_WIDTH)){
          sumexpand+=w;
          numexpand++;
          }
        else{
          remain-=w;
          }
        }
      }

    // Do the layout
    for(child=getFirst(),x=border; child; child=child->getNext()){
      if(child->shown()){
        hints=child->getLayoutHints();
        if(hints&LAYOUT_FIX_WIDTH) w=child->getWidth();
        else if(options&PACK_UNIFORM_WIDTH) w=mw;
        else w=child->getDefaultWidth();
        if((hints&LAYOUT_FILL_X) && !(hints&LAYOUT_FIX_WIDTH)){
          if(sumexpand>0){
            t=w*remain;
            FXASSERT(sumexpand>0);
            w=t/sumexpand;
            e+=t%sumexpand;
            if(e>=sumexpand){w++;e-=sumexpand;}
            }
          else{
            FXASSERT(numexpand>0);
            w=remain/numexpand;
            e+=remain%numexpand;
            if(e>=numexpand){w++;e-=numexpand;}
            }
          }
        child->position(x,border,w,height-(border<<1));
        x+=w;
        }
      }
    }

  // Vertical
  else{

    // Get maximum size if uniform packed
    if(options&PACK_UNIFORM_HEIGHT) mh=maxChildHeight();

    // Space available
    remain=height-(border<<1);

    // Find number of paddable children and total space remaining
    for(child=getFirst(); child; child=child->getNext()){
      if(child->shown()){
        hints=child->getLayoutHints();
        if(hints&LAYOUT_FIX_HEIGHT) h=child->getHeight();
        else if(options&PACK_UNIFORM_HEIGHT) h=mh;
        else h=child->getDefaultHeight();
        FXASSERT(h>=0);
        if((hints&LAYOUT_FILL_Y) && !(hints&LAYOUT_FIX_HEIGHT)){
          sumexpand+=h;
          numexpand++;
          }
        else{
          remain-=h;
          }
        }
      }

    // Do the layout
    for(child=getFirst(),y=border; child; child=child->getNext()){
      if(child->shown()){
        hints=child->getLayoutHints();
        if(hints&LAYOUT_FIX_HEIGHT) h=child->getHeight();
        else if(options&PACK_UNIFORM_HEIGHT) h=mh;
        else h=child->getDefaultHeight();
        if((hints&LAYOUT_FILL_Y) && !(hints&LAYOUT_FIX_HEIGHT)){
          if(sumexpand>0){
            t=h*remain;
            FXASSERT(sumexpand>0);
            h=t/sumexpand;
            e+=t%sumexpand;
            if(e>=sumexpand){h++;e-=sumexpand;}
            }
          else{
            FXASSERT(numexpand>0);
            h=remain/numexpand;
            e+=remain%numexpand;
            if(e>=numexpand){h++;e-=numexpand;}
            }
          }
        child->position(border,y,width-(border<<1),h);
        y+=h;
        }
      }
    }
  flags&=~FLAG_DIRTY;
  }


void FXPopup::drawBorderRectangle(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  dc.setForeground(borderColor);
  dc.drawRectangle(x,y,w-1,h-1);
  }


void FXPopup::drawRaisedRectangle(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  dc.setForeground(shadowColor);
  dc.fillRectangle(x,y+h-1,w,1);
  dc.fillRectangle(x+w-1,y,1,h);
  dc.setForeground(hiliteColor);
  dc.fillRectangle(x,y,w,1);
  dc.fillRectangle(x,y,1,h);
  }


void FXPopup::drawSunkenRectangle(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  dc.setForeground(shadowColor);
  dc.fillRectangle(x,y,w,1);
  dc.fillRectangle(x,y,1,h);
  dc.setForeground(hiliteColor);
  dc.fillRectangle(x,y+h-1,w,1);
  dc.fillRectangle(x+w-1,y,1,h);
  }


void FXPopup::drawRidgeRectangle(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  dc.setForeground(hiliteColor);
  dc.fillRectangle(x,y,w,1);
  dc.fillRectangle(x,y,1,h);
  dc.fillRectangle(x+1,y+h-2,w-2,1);
  dc.fillRectangle(x+w-2,y+1,1,h-2);
  dc.setForeground(shadowColor);
  dc.fillRectangle(x+1,y+1,w-3,1);
  dc.fillRectangle(x+1,y+1,1,h-3);
  dc.fillRectangle(x,y+h-1,w,1);
  dc.fillRectangle(x+w-1,y,1,h);
  }


void FXPopup::drawGrooveRectangle(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  dc.setForeground(shadowColor);
  dc.fillRectangle(x,y,w,1);
  dc.fillRectangle(x,y,1,h);
  dc.fillRectangle(x+1,y+h-2,w-2,1);
  dc.fillRectangle(x+w-2,y+1,1,h-2);
  dc.setForeground(hiliteColor);
  dc.fillRectangle(x+1,y+1,w-2,1);
  dc.fillRectangle(x+1,y+1,1,h-2);
  dc.fillRectangle(x+1,y+h-1,w,1);
  dc.fillRectangle(x+w-1,y+1,1,h);
  }


void FXPopup::drawDoubleRaisedRectangle(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  dc.setForeground(baseColor);
  dc.fillRectangle(x,y,w-1,1);
  dc.fillRectangle(x,y,1,h-1);
  dc.setForeground(hiliteColor);
  dc.fillRectangle(x+1,y+1,w-2,1);
  dc.fillRectangle(x+1,y+1,1,h-2);
  dc.setForeground(shadowColor);
  dc.fillRectangle(x+1,y+h-2,w-2,1);
  dc.fillRectangle(x+w-2,y+1,1,h-1);
  dc.setForeground(borderColor);
  dc.fillRectangle(x,y+h-1,w,1);
  dc.fillRectangle(x+w-1,y,1,h);
  }


void FXPopup::drawDoubleSunkenRectangle(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  dc.setForeground(shadowColor);
  dc.fillRectangle(x,y,w-1,1);
  dc.fillRectangle(x,y,1,h-1);
  dc.setForeground(borderColor);
  dc.fillRectangle(x+1,y+1,w-3,1);
  dc.fillRectangle(x+1,y+1,1,h-3);
  dc.setForeground(hiliteColor);
  dc.fillRectangle(x,y+h-1,w,1);
  dc.fillRectangle(x+w-1,y,1,h);
  dc.setForeground(baseColor);
  dc.fillRectangle(x+1,y+h-2,w-2,1);
  dc.fillRectangle(x+w-2,y+1,1,h-2);
  }


// Draw border
void FXPopup::drawFrame(FXDCWindow& dc,FXint x,FXint y,FXint w,FXint h){
  switch(options&FRAME_MASK){
    case FRAME_LINE: drawBorderRectangle(dc,x,y,w,h); break;
    case FRAME_SUNKEN: drawSunkenRectangle(dc,x,y,w,h); break;
    case FRAME_RAISED: drawRaisedRectangle(dc,x,y,w,h); break;
    case FRAME_GROOVE: drawGrooveRectangle(dc,x,y,w,h); break;
    case FRAME_RIDGE: drawRidgeRectangle(dc,x,y,w,h); break;
    case FRAME_SUNKEN|FRAME_THICK: drawDoubleSunkenRectangle(dc,x,y,w,h); break;
    case FRAME_RAISED|FRAME_THICK: drawDoubleRaisedRectangle(dc,x,y,w,h); break;
    }
  }


// Handle repaint
long FXPopup::onPaint(FXObject*,FXSelector,void* ptr){
  FXEvent *ev=(FXEvent*)ptr;
  FXDCWindow dc(this,ev);
  dc.setForeground(backColor);
  dc.fillRectangle(border,border,width-(border<<1),height-(border<<1));
  drawFrame(dc,0,0,width,height);
  return 1;
  }


// Moving focus up
long FXPopup::onFocusUp(FXObject* sender,FXSelector sel,void* ptr){
  if(!(options&POPUP_HORIZONTAL)) return FXPopup::onFocusPrev(sender,sel,ptr);
  return 0;
  }

// Moving focus down
long FXPopup::onFocusDown(FXObject* sender,FXSelector sel,void* ptr){
  if(!(options&POPUP_HORIZONTAL)) return FXPopup::onFocusNext(sender,sel,ptr);
  return 0;
  }

// Moving focus left
long FXPopup::onFocusLeft(FXObject* sender,FXSelector sel,void* ptr){
  if(options&POPUP_HORIZONTAL) return FXPopup::onFocusPrev(sender,sel,ptr);
  return 0;
  }

// Moving focus right
long FXPopup::onFocusRight(FXObject* sender,FXSelector sel,void* ptr){
  if(options&POPUP_HORIZONTAL) return FXPopup::onFocusNext(sender,sel,ptr);
  return 0;
  }

// Focus moved down; wrap back to begin if at end
long FXPopup::onFocusNext(FXObject*,FXSelector,void* ptr){
  FXWindow *child;
  if(getFocus()){
    child=getFocus()->getNext();
    while(child){
      if(child->shown()){
        if(child->handle(this,FXSEL(SEL_FOCUS_SELF,0),ptr)) return 1;
        }
      child=child->getNext();
      }
    }
  child=getFirst();
  while(child){
    if(child->shown()){
      if(child->handle(this,FXSEL(SEL_FOCUS_SELF,0),ptr)) return 1;
      }
    child=child->getNext();
    }
  return 0;
  }


// Focus moved up; wrap back to end if at begin
long FXPopup::onFocusPrev(FXObject*,FXSelector,void* ptr){
  FXWindow *child;
  if(getFocus()){
    child=getFocus()->getPrev();
    while(child){
      if(child->shown()){
        if(child->handle(this,FXSEL(SEL_FOCUS_SELF,0),ptr)) return 1;
        }
      child=child->getPrev();
      }
    }
  child=getLast();
  while(child){
    if(child->shown()){
      if(child->handle(this,FXSEL(SEL_FOCUS_SELF,0),ptr)) return 1;
      }
    child=child->getPrev();
    }
  return 0;
  }


// Moved into the popup:- tell the target
long FXPopup::onEnter(FXObject* sender,FXSelector sel,void* ptr){
  FXEvent* event=(FXEvent*)ptr;
  FXint px, py;
  FXShell::onEnter(sender,sel,ptr);
//  if(event->code==CROSSINGNORMAL){
  //if(((FXEvent*)ptr)->code!=CROSSINGGRAB){
    translateCoordinatesTo(px,py,getParent(),event->win_x,event->win_y); // Patch from Michael Nold <mn@sol-3.de>
    if(contains(px,py) && getGrabOwner()->grabbed()) getGrabOwner()->ungrab();
//    }
  return 1;
  }


// Moved outside the popup:- tell the target
long FXPopup::onLeave(FXObject* sender,FXSelector sel,void* ptr){
  FXEvent* event=(FXEvent*)ptr;
  FXint px,py;
  FXShell::onLeave(sender,sel,ptr);
//  if(event->code==CROSSINGNORMAL){
  //if(((FXEvent*)ptr)->code!=CROSSINGGRAB){
    translateCoordinatesTo(px,py,getParent(),event->win_x,event->win_y); // Patch from Michael Nold <mn@sol-3.de>
    if(!contains(px,py) && shown() && !getGrabOwner()->grabbed() && getGrabOwner()->shown()) getGrabOwner()->grab();
//    }
  return 1;
  }


// Moved (while outside the popup):- tell the target
long FXPopup::onMotion(FXObject*,FXSelector,void* ptr){
  FXEvent* ev=(FXEvent*)ptr;
  FXint xx,yy;
  if(contains(ev->root_x,ev->root_y)){
    if(getGrabOwner()->grabbed()) getGrabOwner()->ungrab();
    }
  else{
    getGrabOwner()->getParent()->translateCoordinatesFrom(xx,yy,getRoot(),ev->root_x,ev->root_y);
    if(!getGrabOwner()->contains(xx,yy)){
      if(!getGrabOwner()->grabbed() && getGrabOwner()->shown()) getGrabOwner()->grab();
      }
    }
  return 1;
  }


// Window may have appeared under the cursor, so ungrab if it was grabbed
long FXPopup::onMap(FXObject* sender,FXSelector sel,void* ptr){
  FXint x,y; FXuint buttons;
  FXShell::onMap(sender,sel,ptr);
  getCursorPosition(x,y,buttons);
  if(0<=x && 0<=y && x<width && y<height){
    FXTRACE((200,"under cursor\n"));
    if(getGrabOwner()->grabbed()) getGrabOwner()->ungrab();
    }
  return 1;
  }


// Pressed button outside popup
long FXPopup::onButtonPress(FXObject*,FXSelector,void*){
  FXTRACE((200,"%s::onButtonPress %p\n",getClassName(),this));
  handle(this,FXSEL(SEL_COMMAND,ID_UNPOST),NULL);
  //popdown(0);
  return 1;
  }


// Released button outside popup
long FXPopup::onButtonRelease(FXObject*,FXSelector,void* ptr){
  FXEvent* event=(FXEvent*)ptr;
  FXTRACE((200,"%s::onButtonRelease %p\n",getClassName(),this));
  if(event->moved){handle(this,FXSEL(SEL_COMMAND,ID_UNPOST),NULL);}
  //popdown(0);
  return 1;
  }


// The widget lost the grab for some reason; unpost the menu
long FXPopup::onUngrabbed(FXObject* sender,FXSelector sel,void* ptr){
  FXShell::onUngrabbed(sender,sel,ptr);
  handle(this,FXSEL(SEL_COMMAND,ID_UNPOST),NULL);
  return 1;
  }


// Key press; escape cancels popup
long FXPopup::onKeyPress(FXObject* sender,FXSelector sel,void* ptr){
  FXEvent* event=(FXEvent*)ptr;
//  if(event->code==KEY_Escape || event->code==KEY_Cancel || event->code==KEY_Alt_L || event->code==KEY_Alt_R){
  if(event->code==KEY_Escape || event->code==KEY_Cancel){
    handle(this,FXSEL(SEL_COMMAND,ID_UNPOST),NULL);
    return 1;
    }
  return FXShell::onKeyPress(sender,sel,ptr);
  }


// Key release; escape cancels popup
long FXPopup::onKeyRelease(FXObject* sender,FXSelector sel,void* ptr){
  FXEvent* event=(FXEvent*)ptr;
  if(event->code==KEY_Escape || event->code==KEY_Cancel){
    handle(this,FXSEL(SEL_COMMAND,ID_UNPOST),NULL);
    return 1;
    }
  return FXShell::onKeyRelease(sender,sel,ptr);
  }


// Unpost menu in case it was its own owner; otherwise
// tell the owner to do so.
long FXPopup::onCmdUnpost(FXObject*,FXSelector,void* ptr){
  FXTRACE((150,"%s::onCmdUnpost %p\n",getClassName(),this));
  if(grabowner){
    grabowner->handle(this,FXSEL(SEL_COMMAND,ID_UNPOST),ptr);
    }
  else{
    popdown();
    if(grabbed()) ungrab();
    }
  return 1;
  }


// Show popup and add to popup stack
void FXPopup::show(){
  if(!(flags&FLAG_SHOWN)){
    FXShell::show();
    prevActive=getApp()->popupWindow;
    if(prevActive) prevActive->nextActive=this;
    getApp()->popupWindow=this;
    setFocus();
    }
  }


// Hide popup and remove from popup stack
void FXPopup::hide(){
  if(flags&FLAG_SHOWN){
    FXShell::hide();
    if(getApp()->popupWindow==this) getApp()->popupWindow=prevActive;
    if(prevActive) prevActive->nextActive=nextActive;
    if(nextActive) nextActive->prevActive=prevActive;
    nextActive=NULL;
    prevActive=NULL;
    killFocus();
    }
  // Focus back to popup under this one, iff this was top one
  }


// Popup the menu at some location
void FXPopup::popup(FXWindow* grabto,FXint x,FXint y,FXint w,FXint h){
  FXint rx,ry,rw,rh;
#ifndef WIN32
  rx=getRoot()->getX();
  ry=getRoot()->getY();
  rw=getRoot()->getWidth();
  rh=getRoot()->getHeight();
#else
  RECT rect;
  MYMONITORINFO minfo;
  HANDLE monitor;

  rect.left=x;
  rect.right=x+w;
  rect.top=y;
  rect.bottom=y+h;

  // Get monitor info if we have this API
  monitor=fxMonitorFromRect(&rect,MONITOR_DEFAULTTOPRIMARY);
  if(monitor){
    memset(&minfo,0,sizeof(minfo));
    minfo.cbSize=sizeof(minfo);
    fxGetMonitorInfo(monitor,&minfo);
    rx=minfo.rcWork.left;
    ry=minfo.rcWork.top;
    rw=minfo.rcWork.right-minfo.rcWork.left;
    rh=minfo.rcWork.bottom-minfo.rcWork.top;
    }

  // Otherwise use the work-area
  else{
    SystemParametersInfo(SPI_GETWORKAREA,sizeof(RECT),&rect,0);
    rx=rect.left;
    ry=rect.top;
    rw=rect.right-rect.left;
    rh=rect.bottom-rect.top;
    }
#endif

  FXTRACE((150,"%s::popup %p\n",getClassName(),this));
  // fox-made-qt: as a Qt menu. The pane counts as shown (not mapped) while
  // it runs, with its owner, so FOX's own unpost (owner's ID_UNPOST, which
  // pops down only a shown pane, and releases the owner's grab) works as is
  if(fmq_known(this)){
    grabowner=grabto;
    flags|=FLAG_SHOWN;
    fmq_popup(this,grabto,x,y,w);
    return;
    }
  grabowner=grabto;
  if((options&POPUP_SHRINKWRAP) || w<=1) w=getDefaultWidth();
  if((options&POPUP_SHRINKWRAP) || h<=1) h=getDefaultHeight();
  if(x+w>rx+rw) x=rx+rw-w;
  if(y+h>ry+rh) y=ry+rh-h;
  if(x<rx) x=rx;
  if(y<ry) y=ry;
  position(x,y,w,h);
  show();
  raise();
  setFocus();
  if(!grabowner) grab();
  }


// Pops down menu and its submenus
void FXPopup::popdown(){
  FXTRACE((150,"%s::popdown %p\n",getClassName(),this));
  if(!grabowner) ungrab();
  grabowner=NULL;
  killFocus();
  hide();
  getApp()->flush(true);
  }


/*
// Popup the menu and grab to the given owner
FXint FXPopup::popup(FXint x,FXint y,FXint w,FXint h){
  FXint rw,rh;
  create();
  if((options&POPUP_SHRINKWRAP) || w<=1) w=getDefaultWidth();
  if((options&POPUP_SHRINKWRAP) || h<=1) h=getDefaultHeight();
  rw=getRoot()->getWidth();
  rh=getRoot()->getHeight();
  if(x+w>rw) x=rw-w;
  if(y+h>rh) y=rh-h;
  if(x<0) x=0;
  if(y<0) y=0;
  position(x,y,w,h);
  show();
  raise();
  return getApp()->runPopup(this);
  }


// Pop down the menu
void FXPopup::popdown(FXint value){
  getApp()->stopModal(this,value);
  hide();
  }
*/

// Close popup
long FXPopup::onCmdChoice(FXObject*,FXSelector,void*){
  //popdown(SELID(sel)-ID_CHOICE);
  return 1;
  }


// Set base color
void FXPopup::setBaseColor(FXColor clr){
  if(baseColor!=clr){
    baseColor=clr;
    update();
    }
  }


// Set highlight color
void FXPopup::setHiliteColor(FXColor clr){
  if(hiliteColor!=clr){
    hiliteColor=clr;
    update();
    }
  }


// Set shadow color
void FXPopup::setShadowColor(FXColor clr){
  if(shadowColor!=clr){
    shadowColor=clr;
    update();
    }
  }


// Set border color
void FXPopup::setBorderColor(FXColor clr){
  if(borderColor!=clr){
    borderColor=clr;
    update();
    }
  }


// Get popup orientation
FXuint FXPopup::getOrientation() const {
  return (options&POPUP_HORIZONTAL);
  }


// Set popup orientation
void FXPopup::setOrientation(FXuint orient){
  FXuint opts=(options&~POPUP_HORIZONTAL) | (orient&POPUP_HORIZONTAL);
  if(options!=opts){
    options=opts;
    recalc();
    }
  }


// Return shrinkwrap mode
FXbool FXPopup::getShrinkWrap() const {
  return (options&POPUP_SHRINKWRAP)!=0;
  }


// Change shrinkwrap mode
void FXPopup::setShrinkWrap(FXbool sw){
  options=sw ? (options|POPUP_SHRINKWRAP) : (options&~POPUP_SHRINKWRAP);
  }


// Change frame border style
void FXPopup::setFrameStyle(FXuint style){
  FXuint opts=(options&~FRAME_MASK) | (style&FRAME_MASK);
  if(options!=opts){
    FXint b=(opts&FRAME_THICK) ? 2 : (opts&(FRAME_SUNKEN|FRAME_RAISED)) ? 1 : 0;
    options=opts;
    if(border!=b){
      border=b;
      recalc();
      }
    update();
    }
  }


// Get frame style
FXuint FXPopup::getFrameStyle() const {
  return (options&FRAME_MASK);
  }


// Unlink popup from active popup stack
FXPopup::~FXPopup(){
  if(getApp()->popupWindow==this) getApp()->popupWindow=prevActive;
  if(prevActive) prevActive->nextActive=nextActive;
  if(nextActive) nextActive->prevActive=prevActive;
  prevActive=(FXPopup*)-1L;
  nextActive=(FXPopup*)-1L;
  grabowner=(FXWindow*)-1L;
  }

}
