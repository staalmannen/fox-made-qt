/*
 * FXTreeList as a Qt tree view (qt/src/FXTreeList.cpp): a click on a row
 * goes through FOX's own mouse handling (a browse tree keeps one item, Ctrl
 * adds one in an extended tree), an arrow expands an item through FOX
 * (SEL_EXPANDED; its children then have rows), collapsed items' children
 * have none, and items' icons show. A program's subclass that leaves
 * painting to FXTreeList, with its own item class (as file managers'
 * folder trees are), is a Qt tree too. Rows are clicked by number (the
 * script's "click <tree> row", "arrow"; the tree is named by its help text).
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

// a program's tree: own messages, no painting of its own
class DataItem : public FXTreeItem {
  FXDECLARE(DataItem)
protected:
  DataItem () {}
public:
  int size;
  DataItem (const FXString &text) : FXTreeItem (text), size (42) {}
};
FXIMPLEMENT(DataItem, FXTreeItem, NULL, 0)

class MyTree : public FXTreeList {
  FXDECLARE(MyTree)
protected:
  MyTree () {}
public:
  int keys;
  MyTree (FXComposite *p, FXObject *tgt, FXSelector sel, FXuint opts) : FXTreeList (p, tgt, sel, opts), keys (0) {}
  long onKeyPress (FXObject *s, FXSelector sel, void *ptr) { keys++; return FXTreeList::onKeyPress (s, sel, ptr); }
};
FXDEFMAP(MyTree) MyTreeMap[] = { FXMAPFUNC(SEL_KEYPRESS, 0, MyTree::onKeyPress) };
FXIMPLEMENT(MyTree, FXTreeList, MyTreeMap, ARRAYNUMBER(MyTreeMap))

class Rec : public FXObject {
  FXDECLARE(Rec)
public:
  enum { ID_BROWSE = 1, ID_EXT, ID_DONE };
  int expanded, commands;
  FXTreeList *browse, *ext;
  MyTree *mine;
  FXTreeItem *m1;
  FXTreeItem *apple, *carrot, *veg, *e[5];
  Rec () : expanded (0), commands (0), browse (NULL), ext (NULL) {}
  long onExpanded (FXObject *, FXSelector, void *) { expanded++; return 1; }
  long onCommand (FXObject *, FXSelector, void *) { commands++; return 1; }
  long onDone (FXObject *, FXSelector, void *) {
    printf ("carrot %d apple %d veg expanded %d (messages %d) ext 0:%d 1:%d 2:%d commands %d\n",
            carrot->isSelected (), apple->isSelected (), veg->isExpanded (), expanded,
            e[0]->isSelected (), e[1]->isSelected (), e[2]->isSelected (), commands);
    CHECK (carrot->isSelected () && !apple->isSelected ());
    CHECK (veg->isExpanded () && expanded == 1);
    CHECK (e[0]->isSelected () && !e[1]->isSelected () && e[2]->isSelected ());
    CHECK (commands >= 3);
    CHECK (m1->isSelected ());   // clicked through the Qt view of the subclass
    printf ("ok\n");
    exit (0);
    return 1;
  }
};
FXDEFMAP(Rec) RecMap[] = {
  FXMAPFUNC(SEL_EXPANDED, Rec::ID_BROWSE, Rec::onExpanded),
  FXMAPFUNC(SEL_COMMAND, Rec::ID_BROWSE, Rec::onCommand),
  FXMAPFUNC(SEL_COMMAND, Rec::ID_EXT, Rec::onCommand),
  FXMAPFUNC(SEL_TIMEOUT, Rec::ID_DONE, Rec::onDone),
};
FXIMPLEMENT(Rec, FXObject, RecMap, ARRAYNUMBER(RecMap))

int main (int argc, char **argv) {
  // browse rows: 0 Fruit, 1 Apple, 2 Banana, 3 Veg (collapsed; then 4 Carrot)
  setenv ("MOTIFQT_SCRIPT", "wait 800; click Browse row 1; wait 200; click Browse row 3 arrow; wait 300;"
          " click Browse row 4; wait 200; click Extended row 0; wait 150; click Extended row 2 ctrl; wait 200; click Mine row 1; wait 300; shot trees.png", 0);
  FXApp app ("trees", "test");
  app.init (argc, argv);
  Rec rec;
  FXMainWindow *win = new FXMainWindow (&app, "trees", NULL, NULL, DECOR_ALL, 0, 0, 600, 220);
  FXHorizontalFrame *row = new FXHorizontalFrame (win, LAYOUT_FILL_X | LAYOUT_FILL_Y);
  FXVerticalFrame *f1 = new FXVerticalFrame (row, FRAME_SUNKEN | FRAME_THICK | LAYOUT_FILL_X | LAYOUT_FILL_Y, 0, 0, 0, 0, 0, 0, 0, 0);
  rec.browse = new FXTreeList (f1, &rec, Rec::ID_BROWSE, TREELIST_BROWSESELECT | TREELIST_SHOWS_LINES | TREELIST_SHOWS_BOXES
                               | TREELIST_ROOT_BOXES | LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.browse->setHelpText ("Browse");
  FXColor px[16 * 16];
  for (int i = 0; i < 16 * 16; i++) px[i] = FXRGB (40, 120, 220);
  FXIcon *icon = new FXIcon (&app, px, 0, IMAGE_OPAQUE, 16, 16);
  FXTreeItem *fruit = rec.browse->appendItem (NULL, "Fruit");
  rec.browse->expandTree (fruit);
  rec.apple = rec.browse->appendItem (fruit, "Apple", icon, icon);
  rec.browse->appendItem (fruit, "Banana");
  rec.veg = rec.browse->appendItem (NULL, "Veg");
  rec.carrot = rec.browse->appendItem (rec.veg, "Carrot");
  FXVerticalFrame *f2 = new FXVerticalFrame (row, FRAME_SUNKEN | FRAME_THICK | LAYOUT_FILL_X | LAYOUT_FILL_Y, 0, 0, 0, 0, 0, 0, 0, 0);
  rec.ext = new FXTreeList (f2, &rec, Rec::ID_EXT, TREELIST_EXTENDEDSELECT | LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.ext->setHelpText ("Extended");
  for (int i = 0; i < 5; i++) rec.e[i] = rec.ext->appendItem (NULL, FXStringFormat ("Item %d", i));
  FXVerticalFrame *f3 = new FXVerticalFrame (row, FRAME_SUNKEN | FRAME_THICK | LAYOUT_FILL_X | LAYOUT_FILL_Y, 0, 0, 0, 0, 0, 0, 0, 0);
  rec.mine = new MyTree (f3, &rec, Rec::ID_EXT + 10, TREELIST_BROWSESELECT | LAYOUT_FILL_X | LAYOUT_FILL_Y);
  rec.mine->setHelpText ("Mine");
  rec.mine->appendItem (NULL, new DataItem ("data 0"));
  rec.m1 = rec.mine->appendItem (NULL, new DataItem ("data 1"));
  app.create ();
  win->show (PLACEMENT_SCREEN);
  app.addTimeout (&rec, Rec::ID_DONE, 3000);
  return app.run ();
}
