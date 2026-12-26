/*
 * FOX's message, input, colour and font dialogs run as Qt's
 * (qt/src/FXDialogBox.cpp, FXMessageBox.cpp, FXInputDialog.cpp): asked
 * through FOX's API, answered by the test script in Qt's dialog ("dialog
 * <answer>", motif-on-qt's docs/testing.md), read back through FOX's API.
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

int main (int argc, char **argv)
{
  setvbuf (stdout, NULL, _IONBF, 0);
  FXApp app ("dialogs", "fox-made-qt");
  app.init (argc, argv);
  FXMainWindow *win = new FXMainWindow (&app, "dialogs", NULL, NULL, DECOR_ALL, 0, 0, 200, 100);
  app.create ();
  win->show ();

  /* message boxes: the button pressed as FOX's MBOX_CLICKED_* */
  CHECK (FXMessageBox::question (win, MBOX_YES_NO_CANCEL, "Save", "Save %s?", "x.txt") == MBOX_CLICKED_NO);
  CHECK (FXMessageBox::warning (win, MBOX_QUIT_SAVE_CANCEL, "Quit", "Unsaved changes") == MBOX_CLICKED_SAVE);
  CHECK (FXMessageBox::error (&app, MBOX_OK, "Error", "It broke") == MBOX_CLICKED_CANCEL);   /* escaped */
  CHECK (FXMessageBox::information (win, MBOX_OK, "Info", "Done") == MBOX_CLICKED_OK);

  /* input: a string; an integer, out of range first */
  FXString s = "x";
  CHECK (FXInputDialog::getString (s, win, "Name", "Your name:"));
  CHECK (s == "Ada Lovelace");
  FXint n = 5;
  CHECK (FXInputDialog::getInteger (n, win, "Count", "How many:", NULL, 1, 10));
  printf ("integer %d\n", n);
  CHECK (n == 7);
  CHECK (!FXInputDialog::getString (s, win, "Cancel", "Me:"));

  /* colour */
  FXColorDialog cd (win, "Colour");
  cd.setRGBA (FXRGB (1, 2, 3));
  CHECK (cd.execute ());
  printf ("colour %06x\n", cd.getRGBA () & 0xffffff);
  CHECK (cd.getRGBA () == FXRGB (0x12, 0x34, 0x56));

  /* font */
  FXFontDialog fd (win, "Font");
  FXFontDesc desc;
  fd.getFontSelection (desc);
  CHECK (fd.execute ());
  fd.getFontSelection (desc);
  printf ("font %s %d %d %d\n", desc.face, desc.size, desc.weight, desc.slant);
  CHECK (!strcmp (desc.face, "DejaVu Sans Mono") && desc.size == 140 && desc.weight == FXFont::Bold && desc.slant != FXFont::Straight);
  printf ("ok\n");
  return 0;
}
