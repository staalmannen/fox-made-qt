// fox-made-qt: FOX's frames drawn with Qt's style (motif-on-qt's
// mq_style.h), shared by our FXFrame.cpp and FXPacker.cpp. Buttons get
// Qt's push button (tool button when toolbar style), text fields, spinners
// and combo/list boxes Qt's field, other sunken frames Qt's frame; other
// raised frames (tool bars, status bars, panels) are flat, as Qt's are.
// MOTIFQT_TOOLKIT_LOOK=1 brings FOX's own frames back.
#ifndef FMQ_LOOK_H
#define FMQ_LOOK_H

#include <X11/Xlib.h>
#include <mq_style.h>

namespace FX {

struct FMQDCPeek : public FXDCWindow {
  static FXID drawable(FXDCWindow& dc) { return static_cast<FMQDCPeek&>(dc).surface->id(); }
  static GC gc(FXDCWindow& dc) { return (GC) static_cast<FMQDCPeek&>(dc).ctx; }
};

enum { FMQ_RAISED = 1, FMQ_SUNKEN = 2, FMQ_THICK = 4 };

static inline int fmq_look_on() {
  static int on = -1;
  if (on < 0) on = mq_use_qt_style();
  return on;
}

// true when drawn: w is the widget whose frame this is
static inline bool fmq_look_rect(FXWindow* w, FXDCWindow& dc, FXint x, FXint y, FXint ww, FXint hh,
                                 int how, FXColor back) {
  if (!fmq_look_on() || ww <= 0 || hh <= 0) return false;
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
  return true;   // raised panels: flat
}

}

#endif
