/*
 * FOX's menus run as Qt menus (qt/src/FXPopup.cpp): menu bar titles,
 * cascades, checks, radios, an option menu and a context menu, answered by
 * the test script ("popup <path>", motif-on-qt's docs/testing.md) and read
 * back through FOX's API and the commands FOX sends.
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

class Rec : public FXObject {
  FXDECLARE(Rec)
public:
  enum { ID_OPEN = 1, ID_A, ID_QUIT, ID_WRAP, ID_LEFT, ID_RIGHT, ID_COPY, ID_TIMEOUT, ID_LAST };
  FXuint done;
  int last;
  FXuval value;
  Rec () : done (0), last (0), value (0) {}
  long onCmd (FXObject *, FXSelector sel, void *ptr) {
    last = FXSELID (sel); value = (FXuval) ptr; done = 1;
    printf ("command %d (%lu)\n", last, (unsigned long) value);
    return 1;
  }
  long onTimeout (FXObject *, FXSelector, void *) { last = -1; done = 1; return 1; }
};
FXDEFMAP(Rec) RecMap[] = {
  FXMAPFUNCS(SEL_COMMAND, Rec::ID_OPEN, Rec::ID_COPY, Rec::onCmd),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_TIMEOUT, Rec::onTimeout),
};
FXIMPLEMENT(Rec, FXObject, RecMap, ARRAYNUMBER(RecMap))

static Rec rec;

static void wait_for (FXApp &app, FXint ms)
{
  rec.done = 0; rec.last = 0;
  app.addTimeout (&rec, Rec::ID_TIMEOUT, ms);
  app.runUntil (rec.done);
  app.removeTimeout (&rec, Rec::ID_TIMEOUT);
}

int main (int argc, char **argv)
{
  setvbuf (stdout, NULL, _IONBF, 0);
  FXApp app ("menus", "fox-made-qt");
  app.init (argc, argv);
  FXMainWindow *win = new FXMainWindow (&app, "menus", NULL, NULL, DECOR_ALL, 0, 0, 300, 200);
  FXMenuBar *bar = new FXMenuBar (win, LAYOUT_SIDE_TOP | LAYOUT_FILL_X);
  FXMenuPane *file = new FXMenuPane (win);
  new FXMenuCommand (file, "&Open\tCtl-O", NULL, &rec, Rec::ID_OPEN);
  FXMenuPane *recent = new FXMenuPane (win);
  new FXMenuCommand (recent, "a.txt", NULL, &rec, Rec::ID_A);
  new FXMenuCascade (file, "&Recent", NULL, recent);
  new FXMenuSeparator (file);
  new FXMenuCommand (file, "&Quit", NULL, &rec, Rec::ID_QUIT);
  FXMenuTitle *tfile = new FXMenuTitle (bar, "&File", NULL, file);
  FXMenuPane *edit = new FXMenuPane (win);
  FXMenuCommand *undo = new FXMenuCommand (edit, "Undo", NULL, &rec, Rec::ID_OPEN);
  undo->disable ();
  FXMenuCheck *wrap = new FXMenuCheck (edit, "Wrap", &rec, Rec::ID_WRAP);
  FXMenuRadio *left = new FXMenuRadio (edit, "Left", &rec, Rec::ID_LEFT);
  FXMenuRadio *right = new FXMenuRadio (edit, "Right", &rec, Rec::ID_RIGHT);
  left->setCheck (TRUE);
  FXMenuTitle *tedit = new FXMenuTitle (bar, "&Edit", NULL, edit);
  FXPopup *sizes = new FXPopup (win);
  new FXOption (sizes, "Small", NULL, NULL, 0, JUSTIFY_HZ_APART | ICON_AFTER_TEXT);
  new FXOption (sizes, "Medium", NULL, NULL, 0, JUSTIFY_HZ_APART | ICON_AFTER_TEXT);
  new FXOption (sizes, "Large", NULL, NULL, 0, JUSTIFY_HZ_APART | ICON_AFTER_TEXT);
  FXOptionMenu *opt = new FXOptionMenu (win, sizes, LAYOUT_TOP | FRAME_RAISED | FRAME_THICK);
  opt->setCurrentNo (1);
  app.create ();
  win->show ();
  wait_for (app, 600);

  /* menu bar: a cascade's item */
  tfile->handle (tfile, FXSEL (SEL_COMMAND, FXWindow::ID_POST), NULL);
  wait_for (app, 5000);
  CHECK (rec.last == Rec::ID_A);
  /* Right in the File menu goes on to Edit: a check item toggles */
  tfile->handle (tfile, FXSEL (SEL_COMMAND, FXWindow::ID_POST), NULL);
  wait_for (app, 5000);
  CHECK (rec.last == Rec::ID_WRAP && rec.value == 1 && wrap->getCheck () == TRUE);
  /* a radio item */
  tedit->handle (tedit, FXSEL (SEL_COMMAND, FXWindow::ID_POST), NULL);
  wait_for (app, 5000);
  CHECK (rec.last == Rec::ID_RIGHT && right->getCheck () == TRUE);
  /* closed: no command, the title is unposted */
  tedit->handle (tedit, FXSEL (SEL_COMMAND, FXWindow::ID_POST), NULL);
  wait_for (app, 1500);
  CHECK (rec.last == -1);
  /* an option menu */
  opt->handle (opt, FXSEL (SEL_COMMAND, FXWindow::ID_POST), NULL);
  wait_for (app, 1500);
  printf ("option %d\n", opt->getCurrentNo ());
  CHECK (opt->getCurrentNo () == 2);
  /* a context menu, run at once */
  FXMenuPane ctx (win);
  new FXMenuCommand (&ctx, "&Copy", NULL, &rec, Rec::ID_COPY);
  ctx.create ();
  rec.last = 0;
  ctx.popup (NULL, 40, 40);
  CHECK (rec.last == Rec::ID_COPY);
  /* panes go before their owner window, as FOX programs delete them */
  delete file; delete recent; delete edit; delete sizes;
  printf ("ok\n");
  return 0;
}
