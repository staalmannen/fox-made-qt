# fox-made-qt: the genuine FOX 1.6 toolkit (fox/, unmodified) built on
# motif-on-qt's Xlib, so FOX programs run on Qt without X11.
#
#   cmake -B build && cmake --build build -j8 && ctest --test-dir build
#
# FOX keeps its own autotools build; CMake copies the tree into the build
# directory (a git checkout's file times would make make rerun automake),
# configures it against motif-on-qt and builds it. motif-on-qt must be
# installed first (MOTIF_ON_QT_PREFIX, default /usr/local).
cmake_minimum_required (VERSION 3.16)
project (fox-made-qt VERSION 1.6.57 LANGUAGES C CXX)

include (ExternalProject)
include (ProcessorCount)

set (MOTIF_ON_QT_PREFIX "/usr/local" CACHE PATH "where motif-on-qt is installed")
set (FMQ_LIBDIR "${CMAKE_INSTALL_PREFIX}/lib/fox-made-qt" CACHE PATH
     "library, pkg-config, fox-config and the FOX applications")
set (FMQ_INCLUDEDIR "${CMAKE_INSTALL_PREFIX}/include/fox-made-qt" CACHE PATH "FOX headers (fox-1.6/)")

# ---- motif-on-qt's Xlib, never the system one ----
# motif-on-qt.pc names its private library directory, wherever the
# distribution put it (lib, lib64, lib/<multiarch>); its pkgconfig/ holds
# x11.pc, xft.pc ... for motif-on-qt's link scripts
find_package (PkgConfig REQUIRED)
set (ENV{PKG_CONFIG_PATH} "${MOTIF_ON_QT_PREFIX}/lib/pkgconfig:${MOTIF_ON_QT_PREFIX}/lib/motif-on-qt/pkgconfig:$ENV{PKG_CONFIG_PATH}")
pkg_get_variable (MQ_PC_LIBDIR motif-on-qt libdir)
if (MQ_PC_LIBDIR)
  set (ENV{PKG_CONFIG_PATH} "${MQ_PC_LIBDIR}/pkgconfig:$ENV{PKG_CONFIG_PATH}")
endif ()
pkg_check_modules (MQ_X11 REQUIRED x11)
pkg_get_variable (MQ_LIBDIR x11 libdir)
pkg_get_variable (MQ_INCLUDEDIR x11 includedir)
if (NOT EXISTS "${MQ_LIBDIR}/libmotif-on-qt.a")
  message (FATAL_ERROR "x11.pc is not motif-on-qt's (${MQ_LIBDIR}): install motif-on-qt "
                       "or set MOTIF_ON_QT_PREFIX")
endif ()
message (STATUS "motif-on-qt Xlib: ${MQ_LIBDIR}")
# motif-on-qt's Xft (Qt fonts, fontconfig patterns): xfe needs a FOX with it
pkg_check_modules (MQ_XFT QUIET xft)
if (MQ_XFT_FOUND AND EXISTS "${MQ_LIBDIR}/libXft.so")
  set (FOX_XFT --with-xft)
  set (FOX_CPPFLAGS "-I${MQ_INCLUDEDIR}")
  foreach (d ${MQ_XFT_INCLUDE_DIRS})
    string (APPEND FOX_CPPFLAGS " -I${d}")
  endforeach ()
  message (STATUS "Xft: motif-on-qt's")
else ()
  set (FOX_XFT --without-xft)
  set (FOX_CPPFLAGS "-I${MQ_INCLUDEDIR}")
  message (STATUS "Xft: no (motif-on-qt built without fontconfig)")
endif ()

# FOX's automake Makefiles want GNU make (make is BSD make on some systems)
find_program (FOX_MAKE NAMES gmake make REQUIRED)

ProcessorCount (NCPU)
if (NCPU EQUAL 0)
  set (NCPU 4)
endif ()

set (FOX_SRC "${CMAKE_BINARY_DIR}/fox-src")

# Static only: a shared libFOX would carry its own copy of the static
# motif-on-qt and the program a second one. Xft is motif-on-qt's own; the
# other X extensions are off (XShm, XRandR ... would be the real client
# libraries talking to a server that is not there).
# FOX 1.6 is C++ of the 2000s: 'register' is an error in C++17, clang's
# default. Its configure throws CXXFLAGS away, so the standard goes in CXX.
set (FOX_CONFIGURE
  ./configure
  "CXX=${CMAKE_CXX_COMPILER} -std=gnu++14" "CC=${CMAKE_C_COMPILER}"
  "CPPFLAGS=${FOX_CPPFLAGS}" "LDFLAGS=-L${MQ_LIBDIR}"
  --x-includes=${MQ_INCLUDEDIR} --x-libraries=${MQ_LIBDIR}
  ${FOX_XFT} --without-xshm --without-shape --without-xcursor
  --without-xrender --without-xrandr --without-xfixes --without-xinput
  --with-opengl=no --disable-shared --enable-static
  --prefix=${CMAKE_INSTALL_PREFIX}
  --libdir=${FMQ_LIBDIR} --bindir=${FMQ_LIBDIR}/bin
  --includedir=${FMQ_INCLUDEDIR}
  --datarootdir=${CMAKE_INSTALL_PREFIX}/share/fox-made-qt)

ExternalProject_Add (fox
  DOWNLOAD_COMMAND ""
  SOURCE_DIR "${FOX_SRC}"
  BUILD_IN_SOURCE 1
  CONFIGURE_COMMAND
    ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR}/fox -DDST=${FOX_SRC}
                     -P ${CMAKE_SOURCE_DIR}/cmake/copy-autotools-tree.cmake
    COMMAND ${FOX_CONFIGURE}
  BUILD_COMMAND ${FOX_MAKE} -j${NCPU}
  INSTALL_COMMAND ""
  # the tests link it; Ninja must know the sub-build makes it
  BUILD_BYPRODUCTS "${FOX_SRC}/src/.libs/libFOX-1.6.a"
  BUILD_ALWAYS 1
  LOG_CONFIGURE 1)

# "cmake --install build" (DESTDIR honoured) runs FOX's own make install.
# The installed fox.pc then gets -L${libdir} (upstream assumes /usr/lib)
# and its private libraries in Libs: libFOX is static only, so a plain
# "pkg-config --libs fox" has to link it (fox-config --libs already does).
install (CODE "execute_process (COMMAND ${FOX_MAKE} install WORKING_DIRECTORY \"${FOX_SRC}\" RESULT_VARIABLE rc)
               if (rc)
                 message (FATAL_ERROR \"make install failed\")
               endif ()
               set (FOX_SRC \"${FOX_SRC}\")
               set (FMQ_LIBDIR \"${FMQ_LIBDIR}\")
               set (MQ_LIBDIR \"${MQ_LIBDIR}\")")
install (SCRIPT cmake/fix-install.cmake)

# fox-made-qt-env: build a FOX program against this FOX (fox-config first
# on PATH, the headers and both libraries' directories in the flags)
configure_file (cmake/fox-made-qt-env.in ${CMAKE_BINARY_DIR}/fox-made-qt-env @ONLY)
install (PROGRAMS ${CMAKE_BINARY_DIR}/fox-made-qt-env DESTINATION ${CMAKE_INSTALL_PREFIX}/bin)

# ---- tests ----
enable_testing ()
set (FOX_LIB "${FOX_SRC}/src/.libs/libFOX-1.6.a")
set (FOX_DEPLIBS -L${MQ_LIBDIR} -lX11 -lXext jpeg png tiff z bz2 pthread dl rt)
if (MQ_XFT_FOUND)
  list (PREPEND FOX_DEPLIBS -L${MQ_LIBDIR} -lXft)
endif ()

add_executable (greyicon tests/greyicon.cpp)
add_dependencies (greyicon fox)
target_include_directories (greyicon PRIVATE "${FOX_SRC}/include")
target_link_libraries (greyicon PRIVATE "${FOX_LIB}" ${FOX_DEPLIBS})
add_test (NAME greyicon COMMAND greyicon)
set_tests_properties (greyicon PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)

# FOX's applications and test programs start, draw and quit headless
set (SMOKE
  adie/adie calculator/calculator pathfinder/PathFinder shutterbug/shutterbug
  tests/hello tests/hello2 tests/button tests/dialog tests/groupbox tests/header
  tests/iconlist tests/layout tests/mditest tests/ratio tests/scribble tests/shutter
  tests/splitter tests/switcher tests/tabbook tests/table tests/wizard tests/foursplit
  tests/dirlist tests/datatarget tests/ControlPanel tests/image tests/dctest)
foreach (p ${SMOKE})
  get_filename_component (n "${p}" NAME)
  add_test (NAME smoke_${n} COMMAND "${FOX_SRC}/${p}" WORKING_DIRECTORY "${FOX_SRC}/tests")
  set_tests_properties (smoke_${n} PROPERTIES TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;HOME=${CMAKE_BINARY_DIR}/test-home;MOTIFQT_SCRIPT=wait 1000\\;quit")
endforeach ()
file (MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/test-home")
