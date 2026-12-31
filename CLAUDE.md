# FOX made Qt (fox-made-qt)

The genuine FOX 1.6 toolkit (`fox/`, unmodified) built on motif-on-qt's
Xlib, so FOX programs run on Qt 6 without X11. FOX draws its own widgets
with core Xlib, so this repository holds the build, tests and comparison;
the Xlib itself lives in motif-on-qt.

## Commands

```bash
cmake -B build && cmake --build build -j8 && ctest --test-dir build
```

motif-on-qt must be installed first (`MOTIF_ON_QT_PREFIX`, default
/usr/local). Headless runs: `QT_QPA_PLATFORM=offscreen MOTIFQT_SCRIPT="wait
1000; shot x.png; quit" build/fox-src/adie/adie`. Side by side with the
real X11 build: `tools/compare.sh adie/adie` (Xvfb, ImageMagick).

## Layout

- `fox/` FOX 1.6.57 as released; never edit it
- `CMakeLists.txt` copies `fox/` to `build/fox-src`, runs FOX's configure
  (static only, X extensions and OpenGL off) and make; `cmake --install`
  runs make install and fixes the installed fox.pc
- `cmake/copy-autotools-tree.cmake` the copy, with generated files' times
  put in order (git does not keep them; make would rerun automake)
- `qt/` our replacements of single FOX source files, laid over the copy
  before every build (`cmake/overlay.cmake`): `qt/src/FXDialogBox.cpp`'s `execute` runs FXFileDialog,
  FXMessageBox, FXColorDialog and FXFontDialog as Qt's dialogs;
  FXMessageBox.cpp tells it the kind, FXInputDialog.cpp its own execute,
  FXFontDialog.cpp keeps the Qt font choice; FXPopup.cpp runs menu
  panes, and combo / list box drop-downs (a pane holding only a list), as
  Qt menus; FXToolTip.cpp shows Qt tooltips; FXRegistry.cpp gives
  Qt's palette as FOX's colours, FXFrame.cpp/FXPacker.cpp (fmq_look.h) draw
  frames with Qt's style, FXCheckButton/FXRadioButton/FXScrollBar.cpp
  their indicators and bars, FXSlider/FXArrowButton/FXMenuButton.cpp sliders
  and arrows, FXTabItem/FXProgressBar.cpp tabs and progress bars,
  FXMenuTitle.cpp menu bar titles, FXToolBarGrip/FXDragCorner/FXSeparator.cpp
  grips, resize corner and separators (fmq_look_part), FXTreeList.cpp
  expanders (when FOX draws the tree), FXMDIChild/FXMDIButton.cpp MDI frames, title bars and buttons
  (fmq_look_mdi_button; in the menu bar Qt's MDI controls), FXDockTitle.cpp
  dock titles, FXDCWindow.cpp focus rectangles (drawFocusRectangle),
  FXKnob.cpp the knob as a dial, FXRealSlider.cpp its slider,
  FXOptionMenu.cpp a combo box face, FXTextField.cpp text fields as Qt
  line edits (mq_widgets.h; edits arrive by a SEL_CHORE), FXText.cpp
  unstyled text as Qt plain text edits (FOX's buffer stays the model),
  FXList.cpp lists and FXTreeList.cpp trees as Qt list / tree views
  (clicks replayed as FOX mouse events from a chore).
  Start each from the upstream
  file and mark our changes
- `tests/filedialog.cpp`, `tests/dialogs.cpp`, `tests/menus.cpp`,
  `tests/tooltips.cpp`, `tests/textfield.cpp`, `tests/text.cpp`, `tests/lists.cpp`, `tests/trees.cpp`, `tests/combos.cpp` FOX's dialog, menu,
  tooltip and text field API on Qt's
- `tests/greyicon.cpp` our check through FOX's API; smoke tests run FOX's
  apps and test programs headless
- `tools/compare.sh` real X11 build vs ours

## Conventions

- Fix gaps in motif-on-qt's Xlib (`src/xlib.cpp`, `src/xconn.cpp`), with a
  check in its `tests/xlib.c`; never patch `fox/` (replace a whole file in
  `qt/` to put Qt underneath FOX)
- After a motif-on-qt change: install it, delete the FOX binaries in
  `build/fox-src` (make does not track the installed library) and rebuild
- Verify against real FOX: `tools/compare.sh`, screenshots side by side
- Commits end with the session attribution trailers; no model names in
  commits; push to `main`

## More

- docs/lessons.md - pitfalls found the hard way
- motif-on-qt's docs/testing.md - `MOTIFQT_SCRIPT` commands
