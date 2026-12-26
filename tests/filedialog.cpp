/*
 * FXFileDialog runs as Qt's file dialog (qt/src/FXDialogBox.cpp): the
 * program asks through FOX's API, the test script answers in the Qt dialog
 * ("file <path>", see motif-on-qt's docs/testing.md), and the program reads
 * the choice back through FOX's API. Runs headless with the script below
 * (CMakeLists.txt); the directory is argv[1].
 */
#include <fx.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(expr) do { if (!(expr)) { fprintf (stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr); exit (1); } } while (0)

int main (int argc, char **argv)
{
  if (argc < 2) return 2;
  setvbuf (stdout, NULL, _IONBF, 0);
  FXString dir = argv[1];
  FXApp app ("filedialog", "fox-made-qt");
  app.init (argc, argv);
  FXMainWindow *win = new FXMainWindow (&app, "filedialog", NULL, NULL, DECOR_ALL, 0, 0, 200, 100);
  app.create ();
  win->show ();

  /* 1: open one file; FOX's comma-separated patterns */
  FXString f = FXFileDialog::getOpenFilename (win, "Open", dir + "/", "Text (*.txt,*.text)\nAll Files (*)");
  printf ("open: %s\n", f.text ());
  CHECK (f == dir + "/a.txt");

  /* 2: save under a new name */
  f = FXFileDialog::getSaveFilename (win, "Save", dir + "/a.txt", "All Files (*)");
  printf ("save: %s\n", f.text ());
  CHECK (f == dir + "/new.dat");

  /* 3: several files, read back with getFilenames */
  FXString *many = FXFileDialog::getOpenFilenames (win, "Open several", dir + "/", "All Files (*)");
  CHECK (many != NULL);
  int n = 0;
  bool a = false, b = false;
  for (; !many[n].empty (); n++) {
    printf ("many: %s\n", many[n].text ());
    if (many[n] == dir + "/a.txt") a = true;
    if (many[n] == dir + "/b.txt") b = true;
  }
  delete [] many;
  CHECK (n == 2 && a && b);

  /* 4: a directory */
  f = FXFileDialog::getOpenDirectory (win, "Directory", dir);
  printf ("directory: %s\n", f.text ());
  CHECK (f == dir + "/sub");

  /* 5: cancelled */
  FXFileDialog d (win, "Cancel me");
  d.setPatternList ("Text (*.txt)\nAll Files (*)");
  d.setCurrentPattern (1);
  d.setDirectory (dir);
  CHECK (!d.execute ());
  CHECK (d.getCurrentPattern () == 1);

  /* 6: an instance, as most programs use it; the pattern is kept */
  FXFileDialog e (win, "Instance");
  e.setPatternList ("Text (*.txt)\nAll Files (*)");
  e.setCurrentPattern (1);
  e.setFilename (dir + "/b.txt");
  CHECK (e.execute ());
  printf ("instance: %s, pattern %d\n", e.getFilename ().text (), e.getCurrentPattern ());
  CHECK (e.getFilename () == dir + "/b.txt");
  CHECK (e.getCurrentPattern () == 1);
  printf ("ok\n");
  return 0;
}
