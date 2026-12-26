# Fails when the transmitter enable of the optical output has a user other
# than ToslinkPower, when something else than the composition names its
# adapter, or when a control register is written outside the download and that
# adapter. Run with: cmake -DROOT=<project> -P check_toslink_register_users.cmake
cmake_policy(SET CMP0057 NEW)
if(NOT IS_DIRECTORY "${ROOT}/components" OR NOT IS_DIRECTORY "${ROOT}/main")
  message(FATAL_ERROR "ROOT is not the firmware project: '${ROOT}'")
endif()
set(dsp "components/dsp_core")
set(port "${dsp}/include/dsp/toslink_register_port.hpp")
set(adapter "${dsp}/include/dsp/toslink_enable_register.hpp"
  "${dsp}/src/toslink_enable_register.cpp")
set(user "${dsp}/include/dsp/toslink_power.hpp"
  "${dsp}/src/toslink_power.cpp")
set(address "${dsp}/include/dsp/datasheet_register_constants.hpp"
  "${dsp}/src/toslink_enable_register.cpp")
# The download stops the PLL; the adapter writes SPDIF_TX_EN.
set(register_writers "${dsp}/src/adau_boot.cpp"
  "${dsp}/src/adau_registers.cpp" "${dsp}/include/dsp/adau_registers.hpp"
  "${dsp}/src/toslink_enable_register.cpp")
file(GLOB_RECURSE sources RELATIVE "${ROOT}"
  "${ROOT}/components/*.[ch]pp" "${ROOT}/components/*.[ch]"
  "${ROOT}/main/*.[ch]pp" "${ROOT}/main/*.[ch]")
set(users "")
foreach(source IN LISTS sources)
  file(READ "${ROOT}/${source}" text)
  if(text MATCHES "IToslinkEnableRegister" AND NOT source STREQUAL port
      AND NOT source IN_LIST adapter)
    list(APPEND users "${source}")
    if(NOT source IN_LIST user)
      message(SEND_ERROR "${source} uses IToslinkEnableRegister")
    endif()
  endif()
  if(text MATCHES "ToslinkEnableRegister[^a-zA-Z]|toslink_enable_register"
      AND NOT text MATCHES "IToslinkEnableRegister"
      AND NOT source IN_LIST adapter AND NOT source MATCHES "^main/")
    message(SEND_ERROR "${source} names the adapter of SPDIF_TX_EN")
  endif()
  if(text MATCHES "kRegSpdifTxEn|0xF690" AND NOT source IN_LIST address)
    message(SEND_ERROR "${source} names SPDIF_TX_EN")
  endif()
  if(text MATCHES "write16[ \t\r\n]*\\(" AND NOT source IN_LIST register_writers)
    message(SEND_ERROR "${source} writes a control register")
  endif()
endforeach()
if(users STREQUAL "")
  message(SEND_ERROR "IToslinkEnableRegister has no user: ToslinkPower is gone")
endif()
