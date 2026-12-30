// fox-made-qt: FOX's frames drawn with Qt's style (motif-on-qt's
// mq_style.h), shared by our FXFrame.cpp and FXPacker.cpp. Buttons get
// Qt's push button (tool button when toolbar style), text fields, spinners
// and combo/list boxes Qt's field, other sunken frames Qt's frame; other
// raised frames (tool bars, status bars, panels) are flat, as Qt's are.
// MOTIFQT_TOOLKIT_LOOK=1 brings FOX's own frames back.
#ifndef FMQ_LOOK_H
#define FMQ_LOOK_H

#include "FXDCWindow.h"
#include "FXLabel.h"
#include "FXButton.h"
#include "FXToggleButton.h"
#include "FXTriStateButton.h"
#include "FXMenuButton.h"
#include "FXArrowButton.h"
#include "FXPopup.h"
#include "FXOptionMenu.h"
#include "FXTextField.h"
#include "FXPacker.h"
#include "FXObjectList.h"
#include "FXScrollArea.h"
#include "FXList.h"
#include "FXSpinner.h"
#include "FXRealSpinner.h"
#include "FXComboBox.h"
#include "FXListBox.h"
#include "FXHeader.h"
#include "FXGroupBox.h"
#include "FXTabBar.h"
#include "FXTabBook.h"
#include "FXTabItem.h"
#include "FXToolBar.h"
#include "FXMenuBar.h"
#include "FXMenuPane.h"
#include "FXMDIButton.h"
#include "FXMDIChild.h"
#include "FXFont.h"
#include <X11/Xlib.h>
#include <mq_style.h>

namespace FX {

struct FMQDCPeek : public FXDCWindow {
  static FXID drawable(FXDCWindow& dc) { return static_cast<FMQDCPeek&>(dc).surface->id(); }
  static GC gc(FXDCWindow& dc) { return (GC) static_cast<FMQDCPeek&>(dc).ctx; }
};

enum { FMQ_RAISED = 1, FMQ_SUNKEN = 2, FMQ_THICK = 4, FMQ_GROOVE = 8 };

static inline int fmq_look_on() {
  static int on = -1;
  if (on < 0) on = mq_use_qt_style();
  return on;
}

// true when drawn: w is the widget whose frame this is
static inline bool fmq_look_rect(FXWindow* w, FXDCWindow& dc, FXint x, FXint y, FXint ww, FXint hh,
                                 int how, FXColor back) {
  if (!fmq_look_on() || ww <= 0 || hh <= 0) return false;
  // parts of a widget: header sections, a group box's frame below its title
  if (w->isMemberOf(FXMETACLASS(FXHeader)) || ((how & FMQ_GROOVE) && w->isMemberOf(FXMETACLASS(FXGroupBox)))) {
    Display* dpy = (Display*) w->getApp()->getDisplay();
    FXID d = FMQDCPeek::drawable(dc);
    GC gc = FMQDCPeek::gc(dc);
    if (!dpy || !d || !gc) return false;
    int state = w->isEnabled() ? 0 : MQ_STYLE_DISABLED;
    if (how & FMQ_SUNKEN) state |= MQ_STYLE_SUNKEN;
    mq_style_draw(dpy, d, gc, (how & FMQ_GROOVE) ? MQ_STYLE_GROUP_FRAME : MQ_STYLE_HEADER, state, x, y, ww, hh, -1);
    return true;
  }
  if (how & FMQ_GROOVE) return false;
  bool whole = x <= 1 && y <= 1 && x + ww >= w->getWidth() - 1 && y + hh >= w->getHeight() - 1;
  if (!whole) return false;
  Display* dpy = (Display*) w->getApp()->getDisplay();
  FXID d = FMQDCPeek::drawable(dc);
  GC gc = FMQDCPeek::gc(dc);
  if (!dpy || !d || !gc) return false;
  int state = w->isEnabled() ? 0 : MQ_STYLE_DISABLED;
  long rgb = ((long) FXREDVAL(back) << 16) | ((long) FXGREENVAL(back) << 8) | FXBLUEVAL(back);
  bool button = w->isMemberOf(FXMETACLASS(FXButton)) || w->isMemberOf(FXMETACLASS(FXToggleButton)) ||
                w->isMemberOf(FXMETACLASS(FXTriStateButton)) || w->isMemberOf(FXMETACLASS(FXMenuButton)) ||
                w->isMemberOf(FXMETACLASS(FXArrowButton)) || w->isMemberOf(FXMETACLASS(FXOptionMenu));
  if (button) {
    bool toolbar = false;
    if (w->isMemberOf(FXMETACLASS(FXButton))) toolbar = (((FXButton*) w)->getButtonStyle() & BUTTON_TOOLBAR) != 0;
    else if (w->isMemberOf(FXMETACLASS(FXToggleButton))) toolbar = (((FXToggleButton*) w)->getToggleStyle() & TOGGLEBUTTON_TOOLBAR) != 0;
    else if (w->isMemberOf(FXMETACLASS(FXMenuButton))) toolbar = (((FXMenuButton*) w)->getButtonStyle() & MENUBUTTON_TOOLBAR) != 0;
    else if (w->isMemberOf(FXMETACLASS(FXArrowButton))) toolbar = (((FXArrowButton*) w)->getArrowStyle() & ARROW_TOOLBAR) != 0;
    if (how & FMQ_SUNKEN) state |= MQ_STYLE_SUNKEN;
    if (w->hasFocus()) state |= MQ_STYLE_FOCUS;
    if (w->isMemberOf(FXMETACLASS(FXButton)) && w->isDefault()) state |= MQ_STYLE_DEFAULT;
    if (toolbar) {
      if (!(how & FMQ_SUNKEN)) state |= MQ_STYLE_RAISED;
      mq_style_draw(dpy, d, gc, MQ_STYLE_TOOL_BUTTON, state, 0, 0, w->getWidth(), w->getHeight(), rgb);
    } else
      mq_style_draw(dpy, d, gc, MQ_STYLE_BUTTON, state, 0, 0, w->getWidth(), w->getHeight(), rgb);
    return true;
  }
  if (how & FMQ_SUNKEN) {
    bool field = w->isMemberOf(FXMETACLASS(FXTextField)) || w->isMemberOf(FXMETACLASS(FXSpinner)) ||
                 w->isMemberOf(FXMETACLASS(FXRealSpinner)) || w->isMemberOf(FXMETACLASS(FXComboBox)) ||
                 w->isMemberOf(FXMETACLASS(FXListBox));
    if (field) mq_style_draw(dpy, d, gc, MQ_STYLE_FIELD, state, x, y, ww, hh, rgb);
    else mq_style_draw(dpy, d, gc, MQ_STYLE_FRAME, state | MQ_STYLE_SUNKEN, x, y, ww, hh, rgb);
    return true;
  }
  // a menu bar: Qt's menu bar (its titles are FXMenuTitle.cpp's)
  if (w->isMemberOf(FXMETACLASS(FXMenuBar))) {
    mq_style_draw(dpy, d, gc, MQ_STYLE_MENU_BAR, state, x, y, ww, hh, rgb);
    return true;
  }
  // a tab book's pages: Qt's tab widget frame
  if (w->getParent() && w->getParent()->isMemberOf(FXMETACLASS(FXTabBook)) && !w->isMemberOf(FXMETACLASS(FXTabItem))) {
    mq_style_draw(dpy, d, gc, MQ_STYLE_TAB_PANE, state, x, y, ww, hh, rgb);
    return true;
  }
  return true;   // raised panels: flat
}

// any mq_style_draw kind at (x, y, ww, hh) of w; true when drawn
static inline bool fmq_look_part(FXWindow* w, FXDCWindow& dc, int kind, int state,
                                 FXint x, FXint y, FXint ww, FXint hh) {
  if (!fmq_look_on() || ww <= 0 || hh <= 0) return false;
  Display* dpy = (Display*) w->getApp()->getDisplay();
  FXID d = FMQDCPeek::drawable(dc);
  GC gc = FMQDCPeek::gc(dc);
  if (!dpy || !d || !gc) return false;
  if (!w->isEnabled()) state |= MQ_STYLE_DISABLED;
  mq_style_draw(dpy, d, gc, kind, state, x, y, ww, hh, -1);
  return true;
}

// an MDI child's title bar height, as FXMDIChild::layout computes it
static inline FXint fmq_mdi_title_height(FXMDIChild* c) {
  FXint mh = 0, bh = 0;
  for (FXWindow* k = c->getFirst(); k; k = k->getNext()) {
    if (k->isMemberOf(FXMETACLASS(FXMDIWindowButton))) mh = k->getDefaultHeight();
    else if (k->isMemberOf(FXMETACLASS(FXMDIDeleteButton))) bh = k->getDefaultHeight();
  }
  return FXMAX3(c->getFont()->getFontHeight(), mh, bh) + 2;
}
#define FMQ_MDI_BORDER 4   // FXMDIChild.cpp's BORDERWIDTH

// an MDI child's title bar button: its slice of Qt's title bar and Qt's
// button part (MQ_TITLE_xxx) on it; false (FOX draws it) when the button
// is not on a child's title bar (a maximized child's buttons sit in the
// menu bar)
static inline bool fmq_look_mdi_button(FXWindow* b, FXDCWindow& dc, int part, int state) {
  if (!fmq_look_on() || !b->getParent()) return false;
  if (!b->getParent()->isMemberOf(FXMETACLASS(FXMDIChild))) {
    // a maximized child's buttons, in the menu bar: Qt's MDI controls
    int kind = part == MQ_TITLE_CLOSE ? MQ_STYLE_MDI_CLOSE : part == MQ_TITLE_RESTORE ? MQ_STYLE_MDI_RESTORE
             : part == MQ_TITLE_MINIMIZE ? MQ_STYLE_MDI_MINIMIZE : -1;
    if (kind < 0) return false;
    FXDCWindow& d2 = dc;
    d2.setForeground(b->getParent()->getBackColor());
    d2.fillRectangle(0, 0, b->getWidth(), b->getHeight());
    return fmq_look_part(b, dc, kind, state, 0, 0, b->getWidth(), b->getHeight());
  }
  FXMDIChild* c = (FXMDIChild*) b->getParent();
  if (c->isMaximized()) return false;
  Display* dpy = (Display*) b->getApp()->getDisplay();
  FXID d = FMQDCPeek::drawable(dc);
  GC gc = FMQDCPeek::gc(dc);
  if (!dpy || !d || !gc) return false;
  if (c->isActive()) state |= MQ_STYLE_ON;
  if (!b->isEnabled()) state |= MQ_STYLE_DISABLED;
  mq_style_draw_title_bar(dpy, d, gc, FMQ_MDI_BORDER - b->getX(), FMQ_MDI_BORDER - b->getY(),
                          c->getWidth() - 2 * FMQ_MDI_BORDER, fmq_mdi_title_height(c), state, part,
                          0, 0, b->getWidth(), b->getHeight());
  return true;
}

// a check box or radio indicator of size n at (x, y); check is FOX's
// TRUE, FALSE or MAYBE
static inline bool fmq_look_indicator(FXWindow* w, FXDCWindow& dc, int kind, FXuchar check,
                                      FXint x, FXint y, FXint n) {
  if (!fmq_look_on()) return false;
  Display* dpy = (Display*) w->getApp()->getDisplay();
  FXID d = FMQDCPeek::drawable(dc);
  GC gc = FMQDCPeek::gc(dc);
  if (!dpy || !d || !gc) return false;
  int state = w->isEnabled() ? 0 : MQ_STYLE_DISABLED;
  if (check == MAYBE) state |= MQ_STYLE_PARTIAL;
  else if (check) state |= MQ_STYLE_ON;
  if (w->underCursor()) state |= MQ_STYLE_HOVER;
  mq_style_draw(dpy, d, gc, kind, state, x, y, n, n, -1);
  return true;
}

// a scroll bar over the whole widget: FOX's thumb, mode as pressed part
static inline bool fmq_look_scrollbar(FXWindow* w, FXDCWindow& dc, bool vertical, FXint thumbpos,
                                      FXint thumbsize, int pressed) {
  if (!fmq_look_on()) return false;
  Display* dpy = (Display*) w->getApp()->getDisplay();
  FXID d = FMQDCPeek::drawable(dc);
  GC gc = FMQDCPeek::gc(dc);
  if (!dpy || !d || !gc) return false;
  int state = w->isEnabled() ? 0 : MQ_STYLE_DISABLED;
  if (w->underCursor()) state |= MQ_STYLE_HOVER;
  mq_style_draw_scrollbar(dpy, d, gc, 0, 0, w->getWidth(), w->getHeight(), vertical,
                          thumbpos, thumbsize, pressed, state);
  return true;
}

// an arrow (MQ_STYLE_ARROW_*) in the rectangle
static inline bool fmq_look_arrow(FXWindow* w, FXDCWindow& dc, int kind, FXint x, FXint y, FXint ww, FXint hh) {
  if (!fmq_look_on() || ww <= 0 || hh <= 0) return false;
  Display* dpy = (Display*) w->getApp()->getDisplay();
  FXID d = FMQDCPeek::drawable(dc);
  GC gc = FMQDCPeek::gc(dc);
  if (!dpy || !d || !gc) return false;
  mq_style_draw(dpy, d, gc, kind, w->isEnabled() ? 0 : MQ_STYLE_DISABLED, x, y, ww, hh, -1);
  return true;
}

// a slider in the rectangle, the handle's centre at center along it
static inline bool fmq_look_slider(FXWindow* w, FXDCWindow& dc, bool vertical, FXint x, FXint y, FXint ww,
                                   FXint hh, FXint center, int ticks, bool pressed) {
  if (!fmq_look_on()) return false;
  Display* dpy = (Display*) w->getApp()->getDisplay();
  FXID d = FMQDCPeek::drawable(dc);
  GC gc = FMQDCPeek::gc(dc);
  if (!dpy || !d || !gc) return false;
  int state = w->isEnabled() ? 0 : MQ_STYLE_DISABLED;
  if (w->hasFocus()) state |= MQ_STYLE_FOCUS;
  if (w->underCursor()) state |= MQ_STYLE_HOVER;
  mq_style_draw_slider(dpy, d, gc, x, y, ww, hh, vertical, center, ticks, pressed, state);
  return true;
}

}

#endif
