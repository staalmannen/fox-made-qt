# Copy an autotools source tree (SRC) to DST and give its generated files
# their natural order of modification times, so make never tries to rerun
# aclocal, automake or autoconf (git does not keep file times).
# Usage: cmake -DSRC=... -DDST=... -P copy-autotools-tree.cmake
if (NOT EXISTS "${DST}/configure")
  file (COPY "${SRC}/" DESTINATION "${DST}")
endif ()

# inputs oldest, then each generated layer newer than the one before
file (GLOB_RECURSE inputs "${DST}/configure.ac" "${DST}/configure.in" "${DST}/*.am" "${DST}/*.m4")
file (GLOB_RECURSE makefile_ins "${DST}/Makefile.in")
file (GLOB_RECURSE config_h_ins "${DST}/config.h.in" "${DST}/configh.in")
set (layers inputs makefile_ins config_h_ins)
set (stamp 200001010000)
foreach (layer ${layers})
  foreach (f ${${layer}})
    execute_process (COMMAND touch -t ${stamp} "${f}")
  endforeach ()
  math (EXPR stamp "${stamp} + 100")   # one hour later
endforeach ()
# aclocal.m4 after the .m4 inputs, configure after aclocal.m4, Makefile.in after both
execute_process (COMMAND touch -t 200001010030 "${DST}/aclocal.m4")
if (EXISTS "${DST}/configure")
  execute_process (COMMAND touch -t 200001010050 "${DST}/configure")
endif ()
