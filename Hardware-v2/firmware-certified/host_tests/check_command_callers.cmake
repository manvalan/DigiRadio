# Fails when a firmware source outside the command layer asks for a command
# token, or names the key stand-in that only the host tests may define.
# Run with: cmake -DROOT=<project> -P check_command_callers.cmake
if(NOT IS_DIRECTORY "${ROOT}/components" OR NOT IS_DIRECTORY "${ROOT}/main")
  message(FATAL_ERROR "ROOT is not the firmware project: '${ROOT}'")
endif()
set(declaring "components/platform_core/include/platform/explicit_command.hpp")
file(GLOB_RECURSE sources RELATIVE "${ROOT}"
  "${ROOT}/components/*.[ch]pp" "${ROOT}/components/*.[ch]"
  "${ROOT}/main/*.[ch]pp" "${ROOT}/main/*.[ch]")
foreach(source IN LISTS sources)
  file(READ "${ROOT}/${source}" text)
  if(NOT source MATCHES "^components/commands/"
      AND text MATCHES "CommandAuthority::fromCommand")
    message(SEND_ERROR "${source} calls CommandAuthority::fromCommand")
  endif()
  if(NOT source STREQUAL declaring AND text MATCHES "CommandKeyForTests")
    message(SEND_ERROR "${source} names the test-only CommandKeyForTests")
  endif()
endforeach()
