# Fails when the seam of the slot states could change a slot or the OTA data:
# every method of its interface is const, and its adapter and the slot digest
# call no writing function of ESP-IDF.
# Run with: cmake -DROOT=<project> -P check_slot_reads_only.cmake
set(shell "${ROOT}/components/boot_shell")
file(STRINGS "${shell}/include/boot_shell/esp_ota_state_api.hpp" methods
  REGEX "virtual [^~]*$")
if(methods STREQUAL "")
  message(FATAL_ERROR "no method found in the seam of the slot states")
endif()
file(READ "${shell}/include/boot_shell/esp_ota_state_api.hpp" seam)
string(REGEX MATCHALL "virtual [^~;=]*=" declarations "${seam}")
list(LENGTH declarations count)
if(count EQUAL 0)
  message(FATAL_ERROR "no pure method found in the seam of the slot states")
endif()
foreach(declaration IN LISTS declarations)
  if(NOT declaration MATCHES "\\)[ \r\n]*const[ \r\n]*=$")
    message(SEND_ERROR "not a const read: ${declaration}")
  endif()
endforeach()
set(writes "esp_ota_(set|mark|write|begin|end|abort|erase|resume)")
set(writes "${writes}|esp_partition_(write|erase)|esp_flash_(write|erase)")
foreach(source idf_ota_state_api.cpp idf_image_digest.cpp)
  file(READ "${shell}/src/${source}" text)
  if(text MATCHES "${writes}")
    message(SEND_ERROR "${source} calls ${CMAKE_MATCH_0}")
  endif()
endforeach()
