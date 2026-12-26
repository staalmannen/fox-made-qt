# Run by cmake --install after FOX's make install (variables: FOX_SRC,
# FMQ_LIBDIR, MQ_LIBDIR).
#
# - fox.pc: FOX writes its X and image libraries into Libs.private and no
#   -L for its libdir; with a static libFOX every program needs them all.
# - libFOX-1.6.so: a GNU ld script, as motif-on-qt has for -lX11, so a
#   Makefile that says plain -lFOX-1.6 (xfe's, whose configure puts its
#   other libraries first) links the static library and what it needs.
set (dest "$ENV{DESTDIR}${FMQ_LIBDIR}")

set (pc "${dest}/pkgconfig/fox.pc")
file (READ "${pc}" text)
string (REPLACE "Libs: \${FOX_LIBS}"
  "Libs: -L\${libdir} \${FOX_LIBS} \${X_LIBS} \${X_BASE_LIBS} \${X_EXTRA_LIBS} \${GL_LIBS} \${LIBS}" text "${text}")
string (REGEX REPLACE "\nLibs.private:[^\n]*" "" text "${text}")
file (WRITE "${pc}" "${text}")

execute_process (COMMAND sh "${FOX_SRC}/fox-config" --libs OUTPUT_VARIABLE libs OUTPUT_STRIP_TRAILING_WHITESPACE)
separate_arguments (libs UNIX_COMMAND "${libs}")
set (inputs "")
foreach (a ${libs})
  if (a MATCHES "^-l(.*)$")
    set (n "${CMAKE_MATCH_1}")
    if (n STREQUAL "FOX-1.6")
      continue ()
    elseif (EXISTS "${MQ_LIBDIR}/lib${n}.so")
      string (APPEND inputs " ${MQ_LIBDIR}/lib${n}.so")   # motif-on-qt's, never the system's
    else ()
      string (APPEND inputs " ${a}")
    endif ()
  endif ()
endforeach ()
file (WRITE "${dest}/libFOX-1.6.so"
"/* GNU ld script: the static FOX 1.6 on motif-on-qt and what it needs. */
GROUP ( ${FMQ_LIBDIR}/libFOX-1.6.a )
INPUT (${inputs} )
")
message (STATUS "Installing: ${dest}/libFOX-1.6.so (link script)")
