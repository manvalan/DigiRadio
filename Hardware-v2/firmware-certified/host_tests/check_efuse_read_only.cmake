# Fails when a source of the firmware can write an eFuse: the die
# calibration is read only (taratura-temperatura-chip.md, condition 1 of the
# Architect, 26/12). Every eFuse call that writes, burns, protects or opens a
# batch is refused, in every file.
# Run with: cmake -DROOT=<project> -P check_efuse_read_only.cmake
if(NOT IS_DIRECTORY "${ROOT}/components" OR NOT IS_DIRECTORY "${ROOT}/main")
  message(FATAL_ERROR "ROOT is not the firmware project: '${ROOT}'")
endif()
file(GLOB_RECURSE sources RELATIVE "${ROOT}"
  "${ROOT}/components/*.[ch]pp" "${ROOT}/components/*.[ch]"
  "${ROOT}/main/*.[ch]pp" "${ROOT}/main/*.[ch]")
foreach(source IN LISTS sources)
  file(READ "${ROOT}/${source}" text)
  if(text MATCHES "esp_efuse_(write|set|batch|burn)|efuse_hal_program|EFUSE\\.pgm")
    message(SEND_ERROR "${source} can write an eFuse")
  endif()
endforeach()
