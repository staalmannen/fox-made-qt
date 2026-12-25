#!/bin/sh
# compare.sh PROGRAM [ARGS...]: one FOX program side by side, built against
# the system's real X11 and against motif-on-qt (both from fox/, same
# configure options), on the same Xvfb. PROGRAM is a path inside the FOX
# tree, e.g. adie/adie, calculator/calculator, tests/button.
#
# Needs Xvfb, ImageMagick (import, convert) and the system X11 development
# files; the fox-made-qt build in ./build (cmake -B build && cmake --build build).
# Writes compare/NAME-real.png, NAME-qt.png and NAME-both.png.
# WAIT (seconds before the shot, default 3) and STEPS (shell commands run
# against the display before the shot, separated by spaces, "_" for a
# space inside one, e.g. STEPS="xdotool_key_alt+f") adjust it.
set -e
top=$(cd "$(dirname "$0")/.." && pwd)
prog=$1; shift
name=$(basename "$prog")
ours=$top/build/fox-src
real=$top/build-real/fox-src
out=$top/compare
mkdir -p "$out"

[ -x "$ours/$prog" ] || { echo "build fox-made-qt first (cmake --build build)" >&2; exit 1; }

# the same FOX against the real X11, built once
if [ ! -x "$real/$prog" ]; then
  mkdir -p "$top/build-real"
  cmake -DSRC="$top/fox" -DDST="$real" -P "$top/cmake/copy-autotools-tree.cmake"
  (cd "$real" && ./configure --without-xft --without-xshm --without-shape --without-xcursor \
     --without-xrender --without-xrandr --without-xfixes --without-xinput --with-opengl=no \
     --disable-shared --enable-static > ../configure.log && make -j"$(nproc)" > ../build.log)
fi

disp=:47
for k in real qt; do
  if [ $k = real ]; then dir=$real; else dir=$ours; fi
  Xvfb $disp -screen 0 1024x768x24 -nolisten tcp > /dev/null 2>&1 & xp=$!
  sleep 1
  mkdir -p "$out/home-$k"
  (cd "$dir/$(dirname "$prog")" && HOME="$out/home-$k" DISPLAY=$disp QT_QPA_PLATFORM=xcb \
     "./$name" "$@" > "$out/$name-$k.log" 2>&1) & pp=$!
  sleep "${WAIT:-3}"
  for s in $STEPS; do DISPLAY=$disp sh -c "$(echo "$s" | tr '_' ' ')"; sleep 1; done
  DISPLAY=$disp import -window root "$out/$name-$k.png"
  convert "$out/$name-$k.png" -trim +repage "$out/$name-$k.png"
  pkill -f "^\./$name( |$)" 2> /dev/null || true
  kill $pp 2> /dev/null || true
  sleep 0.5
  kill $xp; wait 2> /dev/null || true
done
convert "$out/$name-real.png" "$out/$name-qt.png" -background gray +append "$out/$name-both.png"
echo "$out/$name-both.png"
