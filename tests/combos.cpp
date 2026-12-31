/*
 * FXComboBox / FXListBox drop-downs as Qt menus (qt/src/FXPopup.cpp): the
 * pane holding the list runs as a Qt menu of the list's items, and the
 * choice reaches the box as FOX's own list click (the box takes the text,
 * or text and icon, and sends SEL_COMMAND); a dismissed menu changes
 * nothing. The drop-downs are posted through the boxes' own arrow buttons
 * and answered with the script's "popup <item>".
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

class Rec : public FXObject {
  FXDECLARE(Rec)
public:
  enum { ID_COMBO = 1, ID_LISTBOX, ID_POST1, ID_POST2, ID_POST3, ID_DONE };
  int combo_cmds, listbox_cmds, listbox_index;
  FXComboBox *combo;
  FXListBox *listbox;
  Rec () : combo_cmds (0), listbox_cmds (0), listbox_index (-1), combo (NULL), listbox (NULL) {}
  static void post (FXWindow *box) {
    FXWindow *button = box->getFirst ()->getNext ();   // the field, then the arrow button
    button->handle (box, FXSEL (SEL_COMMAND, FXWindow::ID_POST), NULL);
  }
  long onCombo (FXObject *, FXSelector, void *ptr) { combo_cmds++; printf ("combo \"%s\"\n", (const char *) ptr); return 1; }
  long onListBox (FXObject *, FXSelector, void *ptr) { listbox_cmds++; listbox_index = (int) (FXival) ptr; return 1; }
  long onPost (FXObject *, FXSelector sel, void *) {
    post (FXSELID (sel) == ID_POST2 ? (FXWindow *) listbox : (FXWindow *) combo);
    return 1;
  }
  long onDone (FXObject *, FXSelector, void *) {
    printf ("combo \"%s\" (commands %d) listbox %d (commands %d, index %d) panes %d %d\n", combo->getText ().text (),
            combo_cmds, listbox->getCurrentItem (), listbox_cmds, listbox_index, combo->isPaneShown (), listbox->isPaneShown ());
    CHECK (combo->getText () == "Banana" && combo_cmds == 1);   // the third post was dismissed
    CHECK (listbox->getCurrentItem () == 2 && listbox_cmds == 1 && listbox_index == 2);
    CHECK (!combo->isPaneShown () && !listbox->isPaneShown ());
    printf ("ok\n");
    exit (0);
    return 1;
  }
};
FXDEFMAP(Rec) RecMap[] = {
  FXMAPFUNC(SEL_COMMAND, Rec::ID_COMBO, Rec::onCombo),
  FXMAPFUNC(SEL_COMMAND, Rec::ID_LISTBOX, Rec::onListBox),
  FXMAPFUNCS(SEL_TIMEOUT, Rec::ID_POST1, Rec::ID_POST3, Rec::onPost),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_DONE, Rec::onDone),
};
FXIMPLEMENT(Rec, FXObject, RecMap, ARRAYNUMBER(RecMap))

int main (int argc, char **argv) {
  setenv ("MOTIFQT_SCRIPT", "wait 1200; shot combos.png; popup Banana; wait 800; popup Third; wait 800; popup", 0);
  FXApp app ("combos", "test");
  app.init (argc, argv);
  Rec rec;
  FXMainWindow *win = new FXMainWindow (&app, "combos", NULL, NULL, DECOR_ALL, 0, 0, 360, 160);
  FXVerticalFrame *v = new FXVerticalFrame (win, LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.combo = new FXComboBox (v, 20, &rec, Rec::ID_COMBO, COMBOBOX_STATIC | FRAME_SUNKEN | FRAME_THICK | LAYOUT_FILL_X);
  rec.combo->setNumVisible (4);
  rec.combo->appendItem ("Apple");
  rec.combo->appendItem ("Banana");
  rec.combo->appendItem ("Cherry");
  rec.listbox = new FXListBox (v, &rec, Rec::ID_LISTBOX, FRAME_SUNKEN | FRAME_THICK | LAYOUT_FILL_X);
  rec.listbox->setNumVisible (3);
  FXColor px[16 * 16];
  for (int i = 0; i < 16 * 16; i++) px[i] = FXRGB (40, 160, 80);
  FXIcon *icon = new FXIcon (&app, px, 0, IMAGE_OPAQUE, 16, 16);
  rec.listbox->appendItem ("First", icon);
  rec.listbox->appendItem ("Second");
  rec.listbox->appendItem ("Third", icon);
  app.create ();
  win->show (PLACEMENT_SCREEN);
  app.addTimeout (&rec, Rec::ID_POST1, 1000);
  app.addTimeout (&rec, Rec::ID_POST2, 1800);
  app.addTimeout (&rec, Rec::ID_POST3, 2600);
  app.addTimeout (&rec, Rec::ID_DONE, 3600);
  return app.run ();
}
