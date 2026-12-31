/*
 * FXList as a Qt list view (qt/src/FXList.cpp): a click on a row goes
 * through FOX's own mouse handling (a browse list keeps one item, a plain
 * click in an extended list selects only that item, Ctrl adds one),
 * disabled items refuse it, a double click sends SEL_DOUBLECLICKED, and
 * the target gets SEL_COMMAND. Rows are clicked by number (the script's
 * "click <list> row"; the list is named by its help text).
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)


class Rec : public FXObject {
  FXDECLARE(Rec)
public:
  enum { ID_BROWSE = 1, ID_EXT, ID_DONE };
  int commands, doubles, dbl_index;
  FXList *browse, *ext;
  Rec () : commands (0), doubles (0), dbl_index (-1), browse (NULL), ext (NULL) {}
  long onCommand (FXObject *, FXSelector, void *) { commands++; return 1; }
  long onDouble (FXObject *, FXSelector, void *ptr) { doubles++; dbl_index = (int) (FXival) ptr; return 1; }
  long onDone (FXObject *, FXSelector, void *) {
    printf ("browse current %d selected 1:%d 3:%d  double %d at %d  ext 1:%d 3:%d 4:%d  commands %d\n",
            browse->getCurrentItem (), browse->isItemSelected (1), browse->isItemSelected (3), doubles, dbl_index,
            ext->isItemSelected (1), ext->isItemSelected (3), ext->isItemSelected (4), commands);
    CHECK (browse->isItemSelected (3) && !browse->isItemSelected (1));
    CHECK (!browse->isItemSelected (2));   // disabled: the click on it changed nothing
    CHECK (doubles >= 1 && dbl_index == 3);
    CHECK (!ext->isItemSelected (1) && ext->isItemSelected (3) && ext->isItemSelected (4));
    CHECK (commands >= 4);
    printf ("ok\n");
    exit (0);
    return 1;
  }
};
FXDEFMAP(Rec) RecMap[] = {
  FXMAPFUNC(SEL_COMMAND, Rec::ID_BROWSE, Rec::onCommand),
  FXMAPFUNC(SEL_COMMAND, Rec::ID_EXT, Rec::onCommand),
  FXMAPFUNC(SEL_DOUBLECLICKED, Rec::ID_BROWSE, Rec::onDouble),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_DONE, Rec::onDone),
};
FXIMPLEMENT(Rec, FXObject, RecMap, ARRAYNUMBER(RecMap))

int main (int argc, char **argv) {
  setenv ("MOTIFQT_SCRIPT", "wait 800; click Browse row 1; wait 150; click Browse row 2; wait 150;"
          " click Browse row 3 double; wait 150; click Extended row 1; wait 150; click Extended row 3; wait 150;"
          " click Extended row 4 ctrl; wait 300; shot lists.png", 0);
  FXApp app ("lists", "test");
  app.init (argc, argv);
  Rec rec;
  FXMainWindow *win = new FXMainWindow (&app, "lists", NULL, NULL, DECOR_ALL, 0, 0, 440, 220);
  FXHorizontalFrame *row = new FXHorizontalFrame (win, LAYOUT_FILL_X | LAYOUT_FILL_Y);
  FXVerticalFrame *f1 = new FXVerticalFrame (row, FRAME_SUNKEN | FRAME_THICK | LAYOUT_FILL_X | LAYOUT_FILL_Y, 0, 0, 0, 0, 0, 0, 0, 0);
  rec.browse = new FXList (f1, &rec, Rec::ID_BROWSE, LIST_BROWSESELECT | LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.browse->setHelpText ("Browse");
  FXColor px[16 * 16];
  for (int i = 0; i < 16 * 16; i++) px[i] = FXRGB (40, 120, 220);
  FXIcon *icon = new FXIcon (&app, px, 0, IMAGE_OPAQUE, 16, 16);
  rec.browse->appendItem ("First, with an icon", icon);
  rec.browse->appendItem ("Second");
  rec.browse->appendItem ("Third, disabled");
  rec.browse->disableItem (2);
  rec.browse->appendItem ("Fourth");
  FXVerticalFrame *f2 = new FXVerticalFrame (row, FRAME_SUNKEN | FRAME_THICK | LAYOUT_FILL_X | LAYOUT_FILL_Y, 0, 0, 0, 0, 0, 0, 0, 0);
  rec.ext = new FXList (f2, &rec, Rec::ID_EXT, LIST_EXTENDEDSELECT | LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.ext->setHelpText ("Extended");
  for (int i = 1; i <= 20; i++) rec.ext->appendItem (FXStringFormat ("Item %d", i));
  app.create ();
  win->show (PLACEMENT_SCREEN);
  app.addTimeout (&rec, Rec::ID_DONE, 3000);
  return app.run ();
}
