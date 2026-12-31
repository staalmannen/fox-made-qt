/*
 * FOX's text fields are Qt line edits (qt/src/FXTextField.cpp): typing
 * reaches the contents through SEL_VERIFY and SEL_CHANGED, a target can
 * refuse it, Return sends SEL_COMMAND, Tab moves FOX's focus, integer
 * fields take digits only, and text the program sets shows.
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

class Rec : public FXObject {
  FXDECLARE(Rec)
public:
  enum { ID_A = 1, ID_B, ID_DONE, ID_SET };
  int changed_a, changed_b, commands_a;
  FXTextField *a, *b;
  Rec () : changed_a (0), changed_b (0), commands_a (0), a (NULL), b (NULL) {}
  long onChanged (FXObject *, FXSelector sel, void *) { if (FXSELID (sel) == ID_A) changed_a++; else changed_b++; return 1; }
  long onCommand (FXObject *, FXSelector, void *) { commands_a++; return 1; }
  // A refuses an 'x'
  long onVerify (FXObject *, FXSelector, void *ptr) { return strchr ((const char *) ptr, 'x') != NULL; }
  long onSet (FXObject *, FXSelector, void *) { a->setText ("ab"); a->setCursorPos (2); a->setAnchorPos (2); return 1; }
  long onDone (FXObject *, FXSelector, void *) {
    printf ("a \"%s\" changed %d commands %d  b \"%s\" changed %d  focus %s\n", a->getText ().text (), changed_a,
            commands_a, b->getText ().text (), changed_b, a->hasFocus () ? "a" : b->hasFocus () ? "b" : "?");
    CHECK (a->getText () == "abC");
    CHECK (changed_a == 1);
    CHECK (commands_a == 1);
    CHECK (b->getText () == "12");
    CHECK (changed_b == 2);
    CHECK (b->hasFocus ());
    printf ("ok\n");
    exit (0);
    return 1;
  }
};
FXDEFMAP(Rec) RecMap[] = {
  FXMAPFUNCS(SEL_CHANGED, Rec::ID_A, Rec::ID_B, Rec::onChanged),
  FXMAPFUNC(SEL_COMMAND, Rec::ID_A, Rec::onCommand),
  FXMAPFUNC(SEL_VERIFY, Rec::ID_A, Rec::onVerify),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_SET, Rec::onSet),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_DONE, Rec::onDone),
};
FXIMPLEMENT(Rec, FXObject, RecMap, ARRAYNUMBER(RecMap))

int main (int argc, char **argv)
{
  setenv ("MOTIFQT_SCRIPT", "wait 900; key Shift+C; wait 100; key x; wait 100; key Return; wait 100; key Tab; "
          "wait 100; key 1; wait 100; key q; wait 100; key 2", 0);
  FXApp app ("textfield", "test");
  app.init (argc, argv);
  Rec rec;
  FXMainWindow *win = new FXMainWindow (&app, "textfield", NULL, NULL, DECOR_ALL, 0, 0, 300, 100);
  FXVerticalFrame *v = new FXVerticalFrame (win, LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.a = new FXTextField (v, 20, &rec, Rec::ID_A, TEXTFIELD_NORMAL | LAYOUT_FILL_X);
  rec.b = new FXTextField (v, 20, &rec, Rec::ID_B, TEXTFIELD_NORMAL | TEXTFIELD_INTEGER | LAYOUT_FILL_X);
  app.create ();
  win->show (PLACEMENT_SCREEN);
  rec.a->setFocus ();
  app.addTimeout (&rec, Rec::ID_SET, 400);
  app.addTimeout (&rec, Rec::ID_DONE, 2200);
  return app.run ();
}
