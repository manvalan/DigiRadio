# Fails when the safe Wi-Fi namespace can be written from more than one file:
# only the mirror opens it for writing and only the mirror stores texts.
# Run with: cmake -DROOT=<project> -P check_safe_wifi_writer.cmake
if(NOT IS_DIRECTORY "${ROOT}/components" OR NOT IS_DIRECTORY "${ROOT}/main")
  message(FATAL_ERROR "ROOT is not the firmware project: '${ROOT}'")
endif()
set(mirror "components/boot_shell/src/nvs_safe_network_mirror.cpp")
set(forwarder "components/boot_shell/src/idf_nvs_text_writer.cpp")
set(naming "components/boot_core/include/boot/partition_constants.hpp")
file(GLOB_RECURSE sources RELATIVE "${ROOT}"
  "${ROOT}/components/*.[ch]pp" "${ROOT}/components/*.[ch]"
  "${ROOT}/main/*.[ch]pp" "${ROOT}/main/*.[ch]")
set(writers "")
foreach(source IN LISTS sources)
  file(READ "${ROOT}/${source}" text)
  if(text MATCHES "kSafeWifiNamespace|\"safe_wifi\""
      AND text MATCHES "ReadWrite")
    list(APPEND writers "${source}")
  endif()
  if(NOT source STREQUAL naming AND text MATCHES "\"safe_wifi\"")
    message(SEND_ERROR "${source} spells the safe Wi-Fi namespace")
  endif()
  if(NOT source STREQUAL mirror AND text MATCHES "(\\.|->)setString\\(")
    message(SEND_ERROR "${source} stores a text in NVS")
  endif()
  if(NOT source STREQUAL forwarder AND text MATCHES "nvs_set_str")
    message(SEND_ERROR "${source} calls nvs_set_str")
  endif()
endforeach()
if(NOT writers STREQUAL mirror)
  message(SEND_ERROR "safe_wifi is opened for writing by: '${writers}'")
endif()
