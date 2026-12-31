/*
 * FOX's text widget is a Qt plain text edit (qt/src/FXText.cpp): typing
 * reaches FOX's buffer through replaceText (SEL_INSERTED, SEL_CHANGED),
 * Return types a new line, Qt's selection becomes FOX's, a FOX command on
 * the selection (upper case) shows in Qt with the selection kept, and text
 * the program sets shows.
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

class Rec : public FXObject {
  FXDECLARE(Rec)
public:
  enum { ID_TEXT = 1, ID_SET, ID_CMD, ID_DONE };
  int inserted, changed;
  FXText *t;
  Rec () : inserted (0), changed (0), t (NULL) {}
  long onInserted (FXObject *, FXSelector, void *) { inserted++; return 1; }
  long onChanged (FXObject *, FXSelector, void *) { changed++; return 1; }
  long onSet (FXObject *, FXSelector, void *) { t->setText ("one\ntwo"); t->setCursorPos (3); return 1; }
  long onCmd (FXObject *, FXSelector, void *) {
    printf ("before upper case: \"%s\" selection %d..%d\n", t->getText ().text (), t->getSelStartPos (), t->getSelEndPos ());
    CHECK (t->getText () == "onex\ny\ntwo");
    CHECK (t->getSelStartPos () == 5 && t->getSelEndPos () == 6);   // Qt's Shift+Home
    t->handle (t, FXSEL (SEL_COMMAND, FXText::ID_UPPER_CASE), NULL);
    return 1;
  }
  long onDone (FXObject *, FXSelector, void *) {
    printf ("text \"%s\" inserted %d changed %d\n", t->getText ().text (), inserted, changed);
    CHECK (t->getText () == "onex\nz\ntwo");   // the 'z' replaced Qt's selection: FOX's "Y"
    CHECK (inserted >= 3);
    CHECK (changed >= 3);
    printf ("ok\n");
    exit (0);
    return 1;
  }
};
FXDEFMAP(Rec) RecMap[] = {
  FXMAPFUNC(SEL_INSERTED, Rec::ID_TEXT, Rec::onInserted),
  FXMAPFUNC(SEL_CHANGED, Rec::ID_TEXT, Rec::onChanged),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_SET, Rec::onSet),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_CMD, Rec::onCmd),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_DONE, Rec::onDone),
};
FXIMPLEMENT(Rec, FXObject, RecMap, ARRAYNUMBER(RecMap))

int main (int argc, char **argv)
{
  setenv ("MOTIFQT_SCRIPT", "wait 900; key x; wait 100; key Return; wait 50; key y; wait 100; key Shift+Home; "
          "wait 900; key z", 0);
  FXApp app ("text", "test");
  app.init (argc, argv);
  Rec rec;
  FXMainWindow *win = new FXMainWindow (&app, "text", NULL, NULL, DECOR_ALL, 0, 0, 300, 200);
  rec.t = new FXText (win, &rec, Rec::ID_TEXT, LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.t->setText ("hello\nworld");
  app.create ();
  win->show (PLACEMENT_SCREEN);
  rec.t->setFocus ();
  app.addTimeout (&rec, Rec::ID_SET, 400);
  app.addTimeout (&rec, Rec::ID_CMD, 1600);
  app.addTimeout (&rec, Rec::ID_DONE, 2600);
  return app.run ();
}
