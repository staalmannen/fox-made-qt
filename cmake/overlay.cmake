# Lay our replacements of single upstream files (OVERLAY, qt/) over the
# copied tree DST: with USE_OVERLAY each goes over its upstream file (from
# SRC), without it the upstream one comes back. Run before every build;
# files are written only when different, so make rebuilds only what changed.
# Usage: cmake -DSRC=... -DDST=... -DOVERLAY=... -DUSE_OVERLAY=ON|OFF -P overlay.cmake
file (GLOB_RECURSE overlay RELATIVE "${OVERLAY}" "${OVERLAY}/*")
foreach (f ${overlay})
  if (USE_OVERLAY)
    configure_file ("${OVERLAY}/${f}" "${DST}/${f}" COPYONLY)
  elseif (EXISTS "${SRC}/${f}")
    configure_file ("${SRC}/${f}" "${DST}/${f}" COPYONLY)
  else ()
    file (REMOVE "${DST}/${f}")   # ours only, not an upstream file
  endif ()
endforeach ()

