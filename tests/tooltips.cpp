/*
 * FOX's tooltips shown as Qt's (qt/src/FXToolTip.cpp): the pointer moves
 * onto a button (test script "pointer x y"), FOX's own timing shows its
 * tip; motif-on-qt's mq_tooltip_text() tells what Qt shows.
 */
#include <fx.h>
#include <mq_tooltips.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

class Waiter : public FXObject {
  FXDECLARE(Waiter)
public:
  FXuint done;
  Waiter () : done (0) {}
  long onTimeout (FXObject *, FXSelector, void *) { done = 1; return 1; }
};
FXDEFMAP(Waiter) WaiterMap[] = { FXMAPFUNC(SEL_TIMEOUT, 1, Waiter::onTimeout) };
FXIMPLEMENT(Waiter, FXObject, WaiterMap, ARRAYNUMBER(WaiterMap))

static Waiter waiter;
static void run_for (FXApp &app, FXint ms)
{
  waiter.done = 0;
  app.addTimeout (&waiter, 1, ms);
  app.runUntil (waiter.done);
}

int main (int argc, char **argv)
{
  setvbuf (stdout, NULL, _IONBF, 0);
  FXApp app ("tooltips", "fox-made-qt");
  app.init (argc, argv);
  app.setTooltipPause (200);
  FXMainWindow *win = new FXMainWindow (&app, "tooltips", NULL, NULL, DECOR_ALL, 0, 0, 300, 200, 0, 0, 0, 0);
  FXButton *b = new FXButton (win, "Save\tSave the file", NULL, NULL, 0,
                              BUTTON_NORMAL | LAYOUT_FIX_X | LAYOUT_FIX_Y | LAYOUT_FIX_WIDTH | LAYOUT_FIX_HEIGHT, 20, 20, 100, 30);
  new FXToolTip (&app);
  app.create ();
  win->show ();
  run_for (app, 500);
  FXint x, y;
  b->translateCoordinatesTo (x, y, b->getRoot (), 50, 15);
  printf ("button middle %d %d\n", x, y);
  CHECK (mq_tooltip_text () == NULL);
  run_for (app, 1500);            /* the script moves the pointer onto the button */
  char *t = mq_tooltip_text ();
  printf ("tooltip \"%s\"\n", t ? t : "(none)");
  CHECK (t && !strcmp (t, "Save the file"));
  free (t);
  run_for (app, 1500);            /* and off it */
  CHECK (mq_tooltip_text () == NULL);
  printf ("ok\n");
  return 0;
}
