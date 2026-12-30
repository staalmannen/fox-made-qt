# Lay our replacements of single upstream files (OVERLAY, qt/) over the
# copied tree DST. Run before every build; files are written only when
# different, so make rebuilds only what changed.
# Usage: cmake -DDST=... -DOVERLAY=... -P overlay.cmake
file (GLOB_RECURSE overlay RELATIVE "${OVERLAY}" "${OVERLAY}/*")
foreach (f ${overlay})
  configure_file ("${OVERLAY}/${f}" "${DST}/${f}" COPYONLY)
endforeach ()
