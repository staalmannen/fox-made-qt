# fox-made-qt

The genuine [FOX toolkit](http://fox-toolkit.org) 1.6, unmodified, built on
[motif-on-qt](https://github.com/staalmannen/motif-on-qt)'s Xlib, so FOX
programs compile as usual and run on Qt 6, without X11: on Wayland, on
any platform Qt runs on, or headless.

FOX draws every widget itself with plain Xlib calls (lines, rectangles,
text, images), so it looks exactly as it does on X11: the same toolkit,
just without the X server. The sister projects take the other route for
toolkits that do hand widgets to the system:
[gtk-made-qt](https://github.com/staalmannen/gtk-made-qt) for GTK and
motif-on-qt for Motif and Athena.

## What is here

- `fox/` FOX 1.6.57 exactly as released (Debian's `fox1.6_1.6.57.orig.tar.gz`,
  sha256 `812066cd…a860d235`): the library, its applications Adie (editor),
  Calculator, PathFinder (file manager) and Shutterbug (screenshots), its
  test programs and documentation
- `CMakeLists.txt` builds it against an installed motif-on-qt with FOX's
  own configure and make, and runs the tests
- `qt/` our versions of single FOX source files, laid over the copy at
  build time: the first step from FOX's own widgets to Qt's (below)
- `tests/` our checks; `tools/compare.sh` puts a program built here next to
  the same program built against the real X11

Gaps found in Xlib are fixed in motif-on-qt, never in `fox/`.

## Qt's dialogs

FOX draws its widgets itself, so programs keep FOX's look. Pieces of it
can be swapped for Qt's, one source file at a time, without touching
`fox/` or the programs:

- **File dialogs**: an `FXFileDialog` (and `FXFileDialog::getOpenFilename`
  and friends) runs as Qt's file dialog (`qt/src/FXDialogBox.cpp`, through
  motif-on-qt's `mq_file_dialog`). The program's title, mode, patterns,
  directory and file go in; the choice comes back through FOX's API as from
  FOX's own dialog. Adie, PathFinder and Shutterbug use it.
- **Message boxes**: `FXMessageBox` (its `error`, `warning`, `question`
  and `information` and boxes programs make themselves) runs as Qt's
  message box, with FOX's buttons in FOX's order and the icon of its kind;
  the result is FOX's `MBOX_CLICKED_*` (Escape gives Cancel, as in FOX).
- **Input**: `FXInputDialog` (`getString`, `getInteger`, `getReal`) runs
  as Qt's input dialog; numbers out of range are asked for again, as
  FOX's own dialog refuses them.
- **Colour and font**: `FXColorDialog` and `FXFontDialog` run as Qt's.

- **Menus**: menu panes (menu bar titles, menu buttons, cascades, context
  menus) and option menus run as Qt menus (`qt/src/FXPopup.cpp`, at
  `FXPopup::popup`): FOX's labels with their mnemonics, accelerator text,
  checks, radios, separators, captions, disabled items and cascades.
  Moving across the menu bar, or Left and Right, opens the next title's
  menu. The chosen item then does what a click in FOX's pane does (unpost,
  toggle, its command), so programs see no difference. Item icons are
  shown, read back from FOX's pixmaps with their shape masks.
- **Combo boxes and list boxes**: a drop-down that holds only a list
  (`FXComboBox`, `FXListBox`, and programs' own boxes built the same way)
  runs as a Qt menu of the list's items, icons included, the current one
  checked. The choice reaches the box as a click in FOX's own list, so it
  takes the text (and icon) and tells the program as before. Panes holding
  other widgets (colour wells, trees, extra buttons) stay FOX's.
- **Tooltips**: `FXToolTip` shows Qt's tooltip (`qt/src/FXToolTip.cpp`),
  with FOX's own timing (tooltip pause and time) deciding when.
- **Text fields**: `FXTextField` (also inside spinners, combo boxes and
  dialogs) is a real Qt line edit filling the field's window
  (`qt/src/FXTextField.cpp`, with motif-on-qt's `mq_widgets.h`): Qt's
  editing, selection, clipboard, undo, context menu and input methods.
  FOX keeps the widget: what is typed becomes its contents through
  SEL_VERIFY (a target can still refuse it) and SEL_CHANGED, Return sends
  SEL_COMMAND, Tab moves FOX's focus, data targets update, and text,
  cursor, colours, justification, password and integer/real modes the
  program sets show. A static combo box's field stays FOX's. Keys typed
  into the field no longer reach a target's SEL_KEYPRESS handler.
- **Lists**: `FXList` is a Qt list view laid over the list's window
  (`qt/src/FXList.cpp`, with motif-on-qt's `mq_widgets.h`): item text,
  icons, selected and disabled items, Qt's scroll bars. FOX keeps the
  items, the selection and the scroll position; a click on a row is
  replayed as FOX's own mouse events on that item, so the selection modes,
  Shift/Ctrl, `SEL_CLICKED`/`SEL_DOUBLECLICKED`/`SEL_COMMAND` and the
  target's messages are FOX's. Subclasses (`FXColorList`), lists with items
  of other classes and lists in popups (combo boxes, list boxes) stay
  FOX-drawn. A script finds a list by its help text.
- **Trees**: `FXTreeList` is a Qt tree view laid over the list's window
  (`qt/src/FXTreeList.cpp`, with `mq_widgets.h`'s MqTree): the expanded
  items' children, item text, open and closed icons, selected and disabled
  items. FOX keeps the items, which are expanded and selected, and the
  scroll position; a click is replayed as FOX's own mouse events on the
  item, and the arrows expand and collapse through FOX (`SEL_EXPANDED`,
  `SEL_COLLAPSED`). Subclasses that leave painting to `FXTreeList` (no
  `SEL_PAINT` in their message maps: `FXDirList`, xfe's folder tree) and
  items of any class are shown too (an item class that draws itself
  shows as text and icons); subclasses that paint, and trees in popups
  (`FXTreeListBox`), stay FOX-drawn. The tree and text field hooks sit in
  the class's `handle()`, before `onPaint`, so they hold in programs that
  redefine FOX's `onPaint` functions (xfe's `moderncontrols.cpp`).
- **Text**: `FXText` without syntax colours (text editors, viewers) is a
  real Qt plain text edit (`qt/src/FXText.cpp`). FOX keeps its buffer,
  cursor and selection: what is typed comes back as `insertText`,
  `removeText` or `replaceText` with FOX's SEL_INSERTED, SEL_DELETED,
  SEL_REPLACED and SEL_CHANGED messages (Adie's undo works on them), Qt's
  cursor and selection become FOX's, and the program's own commands (cut,
  upper case, search, undo, goto line) show in Qt. Styled text (Adie's
  syntax colouring) stays FOX's; FOX's line numbers are not shown.
- **Look**: FOX's colours (base, field, text, selection, tooltip, edges)
  default to Qt's palette (`qt/src/FXRegistry.cpp`) unless a foxrc sets
  them; FOX never writes them back to the user's settings. Buttons,
  toggle, menu and arrow buttons and option menus are drawn as Qt's push
  buttons (tool buttons in toolbar style), text fields, spinners, combo
  and list boxes as Qt's fields, other sunken frames as Qt's frame; raised
  panels such as tool bars and status bars are flat, as in Qt
  (`qt/src/FXFrame.cpp`, `FXPacker.cpp`, `fmq_look.h`, with motif-on-qt's
  `mq_style.h`). Check boxes (including FOX's "maybe" state) and radio
  buttons draw Qt's indicators (`qt/src/FXCheckButton.cpp`,
  `FXRadioButton.cpp`), scroll bars are Qt's with FOX's thumb geometry
  (`qt/src/FXScrollBar.cpp`), sliders are Qt's with FOX's head position
  and tick marks (`qt/src/FXSlider.cpp`; the "inside bar" kind stays
  FOX's), and arrow buttons (spinners, scroll arrows) show Qt's arrows
  (`qt/src/FXArrowButton.cpp`), and so do menu buttons, combo and list
  boxes (`qt/src/FXMenuButton.cpp`). Tab items are Qt's tabs, the current
  one selected (`qt/src/FXTabItem.cpp`), with Qt's tab pane around the
  pages; header sections are Qt's; group boxes get Qt's group frame;
  progress bars (not the dial) are Qt's, with FOX's percentage
  (`qt/src/FXProgressBar.cpp`). The menu bar is Qt's, and its titles
  are Qt's menu bar items, highlighted while their menu is open
  (`qt/src/FXMenuTitle.cpp`). Tool bar grips, the status bar's resize
  corner and separators are Qt's (`qt/src/FXToolBarGrip.cpp`,
  `FXDragCorner.cpp`, `FXSeparator.cpp`), and tree lists show Qt's
  branch arrows in place of their +/- boxes (`qt/src/FXTreeList.cpp`).
  MDI child windows get Qt's sub-window frame and title bar, with Qt's
  title buttons (`qt/src/FXMDIChild.cpp`, `FXMDIButton.cpp`; each button
  window draws its slice of the bar); a maximized child's buttons in the
  menu bar are Qt's MDI controls, and dock titles are Qt's
  (`qt/src/FXDockTitle.cpp`). Focus rectangles (on buttons, lists,
  trees ...) are Qt's focus frame, not FOX's dotted line
  (`qt/src/FXDCWindow.cpp`). FXKnob is a Qt dial, with notches for
  its ticks (`qt/src/FXKnob.cpp`), and FXRealSlider a Qt slider
  (`qt/src/FXRealSlider.cpp`). Option menus are Qt combo boxes
  (`qt/src/FXOptionMenu.cpp`). The icon list's rubber band stays FOX's
  (it is XOR'd: drawn again to erase). xfe keeps its own look: it replaces FOX's
  button drawing itself and keeps its colours in its own settings.

FOX's own look, menus, tooltips and dialogs are no longer reachable: the
switches that brought them back are gone. The dialog classes stay FOX's
(programs subclass them); xfe has dialogs of its own (its
`FileDialog` and `MessageBox` classes), which stay as they are; xfw's
font dialog is FOX's, so it becomes Qt's.

## Building

motif-on-qt has to be installed first (by default in `/usr/local`; it puts
its Xlib in `lib/motif-on-qt`, away from the system's). Then:

```bash
cmake -B build && cmake --build build -j8 && ctest --test-dir build
```

```bash
sudo cmake --install build
```

`-DMOTIF_ON_QT_PREFIX=/opt/mq` points at another motif-on-qt install,
`-DCMAKE_INSTALL_PREFIX` sets where FOX goes. FOX needs libjpeg, libpng,
libtiff, zlib and bzip2 development files.

It installs, without touching a system FOX:

- `lib/fox-made-qt/libFOX-1.6.a`, `libCHART-1.6.a`, `pkgconfig/fox.pc`
- `lib/fox-made-qt/bin/`: `fox-config`, `reswrap`, `adie`, `calculator`,
  `PathFinder`, `shutterbug`
- `include/fox-made-qt/fox-1.6/`, `share/fox-made-qt/` (manual pages, docs)

## Building FOX programs

Use FOX's own tools from that directory, as with any FOX:

```bash
g++ hello.cpp -o hello $(/usr/local/lib/fox-made-qt/bin/fox-config --cflags --libs)
```

```bash
PKG_CONFIG_PATH=/usr/local/lib/fox-made-qt/pkgconfig ./configure
```

The library is static only (motif-on-qt is a static library too, and a
shared libFOX would carry a second copy of it), so programs need nothing
of FOX or X11 at run time: only Qt and the image libraries. `libFOX-1.6.so`
next to it is a GNU ld script that pulls in the archive and everything it
needs, so a Makefile that says only `-lFOX-1.6` links too.

### xfe

[Xfe](http://roland65.free.fr/xfe/) 2.2 (file manager, editor, image
viewer, package and archive tools) builds unmodified:

```bash
eval "$(fox-made-qt-env)"
LDFLAGS="$LDFLAGS $FMQ_QT_FIRST_LDFLAGS" ./configure --disable-sn --without-xrandr
```

`fox-made-qt-env` (installed in `bin/`) puts fox-config first on PATH and
sets CPPFLAGS, LDFLAGS and PKG_CONFIG_PATH for fox-made-qt and motif-on-qt;
`fox-made-qt-env make` runs one command with them.

- `--disable-sn` (startup notification needs xcb) and `--without-xrandr`
  (the real client library) leave out X extensions;
- `$FMQ_QT_FIRST_LDFLAGS`: xfe redefines FOX functions in its
  `foxhacks.cpp` (behaviour: keys, focus, settings files, drag and drop)
  and `moderncontrols.cpp` (its own painting of buttons, check boxes,
  scroll bars, tabs, menus ...), which a shared libFOX lets it do. These
  flags allow the multiple definitions and link `libFOX-1.6-qtlook.a`
  first and whole: FOX's painting functions there (`onPaint`, `draw*`,
  `FXPopup::popup`), which are Qt's, are strong and come first, so they
  win; everything else in it is weak, so xfe's behaviour changes win. xfe
  then has Qt's menus, controls, tree and text fields, with its own
  behaviour (`tools/qtlook.py` makes the archive at build time).

## Running headless

```bash
QT_QPA_PLATFORM=offscreen MOTIFQT_SCRIPT="wait 1000; shot adie.png; quit" adie
```

`MOTIFQT_SCRIPT` is motif-on-qt's test script (see its docs/testing.md).

## Not included

- XShm, XRandR, XInput, XCursor, shaped windows and OpenGL: they are X
  extensions, and FOX is built without them.

Text goes through Xft, as in most FOX builds: motif-on-qt has its own Xft
on Qt fonts, with the real fontconfig choosing them, so fonts and sizes
are those of real FOX. A motif-on-qt built without fontconfig gives a FOX
with core fonts (still drawn with Qt's fonts).
- FOX 1.7 (the development series) is not here.

## Licence

FOX is LGPL 2.1 with the FOX Library Licence addendum (`fox/LICENSE`,
`fox/LICENSE_ADDENDUM`). Our files are LGPL 2.1 or later (`LICENSE.LGPL`).
