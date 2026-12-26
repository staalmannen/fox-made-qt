// FOX's colours default to Qt's palette (qt/src/FXRegistry.cpp) and its
// button, field and frame drawing is Qt's style (qt/src/FXFrame.cpp,
// FXPacker.cpp); MOTIFQT_TOOLKIT_LOOK=1 keeps FOX's own.
#include <fx.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <mq_style.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); exit(1); } } while (0)

static unsigned rgb(FXColor c) { return (FXREDVAL(c) << 16) | (FXGREENVAL(c) << 8) | FXBLUEVAL(c); }

int main(int argc, char** argv) {
  bool own = getenv("MOTIFQT_TOOLKIT_LOOK") != NULL;
  FXApp app("look", "fmqtest");
  app.init(argc, argv);
  FXMainWindow* win = new FXMainWindow(&app, "look", NULL, NULL, DECOR_ALL, 0, 0, 200, 80);
  new FXButton(win, "Button", NULL, NULL, 0, FRAME_RAISED | FRAME_THICK | LAYOUT_FIX_X | LAYOUT_FIX_Y | LAYOUT_FIX_WIDTH | LAYOUT_FIX_HEIGHT, 10, 10, 80, 30);
  app.create();
  win->show(PLACEMENT_SCREEN);
  if (own) {
    CHECK(rgb(app.getBaseColor()) == 0xd4d0c8);   // FOX's default
  } else {
    CHECK(rgb(app.getBaseColor()) == mq_style_palette(MQ_PALETTE_WINDOW));
    CHECK(rgb(app.getBackColor()) == mq_style_palette(MQ_PALETTE_BASE));
    CHECK(rgb(app.getSelbackColor()) == mq_style_palette(MQ_PALETTE_HIGHLIGHT));
  }
  for (int i = 0; i < 30; i++) { app.runWhileEvents(); FXThread::sleep(10000000); }
  // FOX's raised frame has a pure white top-left edge (its hilite colour);
  // Qt's button bevel does not draw one there
  Display* dpy = (Display*) app.getDisplay();
  FXWindow* b = win->getFirst();
  XImage* im = XGetImage(dpy, b->id(), 0, 0, b->getWidth(), b->getHeight(), AllPlanes, ZPixmap);
  CHECK(im);
  unsigned edge = XGetPixel(im, 0, 15) & 0xffffff;
  if (own) CHECK(edge == 0xffffff);
  else CHECK(edge != 0xffffff);
  XDestroyImage(im);
  printf("ok\n");
  return 0;
}
