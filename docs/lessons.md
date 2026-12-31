# Lessons

## Building

- Static only. A shared libFOX links its own copy of the static
  motif-on-qt, the program a second one: two Xlib and Qt states, a crash at
  start.
- Configure FOX without the X extensions (XShm, XShape, XCursor, XRender,
  XRandR, XFixes, XInput) and without OpenGL: those are the real client
  libraries, which would talk to an X server with motif-on-qt's Display.
  motif-on-qt also refuses them to a program's `dlopen`.
- Xft is the exception: motif-on-qt implements it (Qt fonts, fontconfig
  patterns), and xfe will not build against a FOX without it. FOX's
  configure hard-codes `-I/usr/include/freetype2`; the build passes
  FreeType's real include path from xft.pc too. Our own test programs need
  `-lXft` before `-lX11`, as fox.pc says.
- A static library cannot name what it needs, and xfe's configure puts
  `-lpng` and friends before `-lFOX-1.6`: the install adds
  `libFOX-1.6.so`, a GNU ld script (as motif-on-qt's `libX11.so`), naming
  motif-on-qt's link scripts by absolute path so the system libX11 is never
  picked instead.
- xfe overrides FOX functions by defining them again (`foxhacks.cpp`);
  that works against a shared libFOX. With the static one, link with
  `-Wl,--allow-multiple-definition`: the program's definitions come first
  and win, as they would.
- FOX's autotools have no maintainer mode: in a git checkout, where file
  times are arbitrary, make reruns aclocal and automake. The build copies
  the tree and sets the generated files' times in order.
- FOX's fox.pc lists no `-L${libdir}` (it assumes /usr/lib) and puts X11
  in `Libs.private`; installed under lib/fox-made-qt and static only, a
  plain `pkg-config --libs fox` would not link. The install step fixes it;
  `fox-config --libs` was right already.
- make does not know about the installed motif-on-qt: after changing it,
  delete the FOX binaries so they are linked again.

## Xlib gaps FOX found (fixed in motif-on-qt)

- `XGetWMColormapWindows`, `XReconfigureWMWindow`.
- Icon masks are depth-1 `ZPixmap` images written with a GC whose colours
  are both all ones: only `XYBitmap` takes the GC's colours.
- Greyed icons are drawn with `XCopyPlane` in `GXandInverted`, then `GXor`;
  QPainter has only some of X's raster operations.
- Window properties must keep their type and format.
- FOX waits in `select()` on the connection without a timeout, and looks
  for events with `XCheckWindowEvent` between `XEventsQueued` and that
  `select()`: such a call must start motif-on-qt's watch on the connection
  again, or the program sleeps for good (seen now and then, mostly with
  tests in parallel).

## Comparing with real FOX

- Xvfb has only 75 dpi bitmap fonts. FOX asks for 9 point at 100 dpi;
  real FOX settles for a 12-pixel Helvetica, ours scales to 12.5 pixels.
  A pixel of difference in text height is that.

## Qt menus under FOX

- FOX's owners (menu titles, menu buttons, option menus) unpost only a
  pane that is shown, and the menu bar unposts through the title that has
  its focus. The Qt menu therefore runs with the pane marked shown (not
  mapped) and its grab owner set, and the title focused, so FOX's own
  unpost path releases grabs and highlights exactly as after its own menu.
- A posting owner grabs and highlights after `popup` returns, so its menu
  runs later, as a chore; a context menu runs at once (its pane is often on
  the stack of a `runModalWhileShown` caller, gone by the next chore).
- FOX paints nothing while a modal Qt menu runs: `FXApp::repaint` first.

## Qt's look under FOX

- FOX's colours come from the registry's SETTINGS section; entries put in
  unmarked (`FXStringDict::replace(key, value, false)`) are used but never
  written back to the user's foxrc.
- `FXColor` is 0xAABBGGRR on little-endian machines: take components with
  `FXREDVAL`/`FXGREENVAL`/`FXBLUEVAL`, never by shifting.
- FXButton and friends call the frame functions (`drawDoubleRaisedRectangle`
  ...) directly, with the default button's frame one pixel in; our hook
  draws Qt's bevel over the whole widget when the rectangle covers it.
- FXPacker has its own copies of FXFrame's frame functions; both files are
  replaced.
- xfe's foxhacks.cpp replaces FOX's widget drawing with its own theme, so
  the Qt look does not reach xfe.
- FOX drops ClientMessages it does not know, so a Qt text field calls back
  (mq_line_edit_set_notify) and the callback only adds a FOX chore; the
  chore (SEL_CHORE on the field, through onCmdInsertString) takes the text
  with SEL_VERIFY and SEL_CHANGED as FOX's own typing does.

- FXText's `replaceText` always sends SEL_REPLACED; FOX's own typing uses
  `insertText` (SEL_INSERTED) and `removeText` (SEL_DELETED). Changes
  taken from the Qt editor use whichever FOX itself would.
- `addChore` keeps one chore per target and selector: pulling from Qt and
  pushing to it use different selectors (ID_INSERT_STRING and
  ID_INSERT_NEWLINE with SEL_CHORE), or one cancels the other.
- FOX buttons take the keyboard focus when clicked (FXButton::canFocus),
  toolbar buttons too: after a click on Adie's Undo button the keys go to
  the button, with genuine FOX as here.
- make does not track motif-on-qt's installed headers: after a struct in
  `mq_widgets.h` changes (MqListItem gained icon fields), delete the .o
  files of the overlays that use it, or they crash on the old layout.
- In an overlay, standard headers go with the other includes at the top:
  further down the file is inside `namespace FX` (std then breaks).
- xfe redefines about 30 FOX functions at link time (`foxhacks.cpp`,
  `moderncontrols.cpp`, linked with --allow-multiple-definition and first,
  so its copies win): `onPaint` of buttons, check boxes, scroll bars, tabs,
  text fields, tree lists ..., `FXApp::dispatchEvent`, `FXPopup::popup`,
  `FXRegistry::read`. A Qt hook inside one of those never runs in xfe.
  Hooks that must hold go in the class's `handle()` (FXIMPLEMENT written
  out), which xfe does not redefine.
