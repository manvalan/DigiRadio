# Fails when a register of the optical transmitter (SPDIF_TX_EN, or TX_PWR of
# POWER_ENABLE1) has a user other than ToslinkPower, when something else than
# the composition names its adapter, or when a control register is written
# outside the download and those adapters.
# Run with: cmake -DROOT=<project> -P check_toslink_register_users.cmake
cmake_policy(SET CMP0057 NEW)
if(NOT IS_DIRECTORY "${ROOT}/components" OR NOT IS_DIRECTORY "${ROOT}/main")
  message(FATAL_ERROR "ROOT is not the firmware project: '${ROOT}'")
endif()
set(dsp "components/dsp_core")
set(constants "${dsp}/include/dsp/datasheet_register_constants.hpp")
set(user "${dsp}/include/dsp/toslink_power.hpp"
  "${dsp}/src/toslink_power.cpp")
# One row per register: its name, its port, its adapter (file stem and class)
# and the words that name its address.
set(registers enable pin)
set(enable_name "SPDIF_TX_EN")
set(enable_port "toslink_register_port.hpp")
set(enable_stem "toslink_enable_register")
set(enable_class "ToslinkEnableRegister")
set(enable_address "kRegSpdifTxEn|0xF690")
set(pin_name "TX_PWR")
set(pin_port "toslink_pin_port.hpp")
set(pin_stem "toslink_pin_register")
set(pin_class "ToslinkPinRegister")
set(pin_address "kRegSpdifTxPower|kSpdifTxPowerBit|0xF051")
# The download stops the PLL; each adapter writes its register.
set(register_writers "${dsp}/src/adau_boot.cpp"
  "${dsp}/src/adau_registers.cpp" "${dsp}/include/dsp/adau_registers.hpp")
foreach(register IN LISTS registers)
  list(APPEND register_writers "${dsp}/src/${${register}_stem}.cpp")
endforeach()
file(GLOB_RECURSE sources RELATIVE "${ROOT}"
  "${ROOT}/components/*.[ch]pp" "${ROOT}/components/*.[ch]"
  "${ROOT}/main/*.[ch]pp" "${ROOT}/main/*.[ch]")

# Checks one source against the rules of one register; counts its users.
function(check_register register source text)
  set(name "${${register}_name}")
  set(class "${${register}_class}")
  set(port "${dsp}/include/dsp/${${register}_port}")
  set(adapter "${dsp}/include/dsp/${${register}_stem}.hpp"
    "${dsp}/src/${${register}_stem}.cpp")
  if(text MATCHES "I${class}" AND NOT source STREQUAL port
      AND NOT source IN_LIST adapter)
    set(${register}_users "${${register}_users};${source}" PARENT_SCOPE)
    if(NOT source IN_LIST user)
      message(SEND_ERROR "${source} uses I${class}")
    endif()
  endif()
  if(text MATCHES "${class}[^a-zA-Z]|${${register}_stem}"
      AND NOT text MATCHES "I${class}"
      AND NOT source IN_LIST adapter AND NOT source MATCHES "^main/")
    message(SEND_ERROR "${source} names the adapter of ${name}")
  endif()
  if(text MATCHES "${${register}_address}" AND NOT source STREQUAL constants
      AND NOT source STREQUAL "${dsp}/src/${${register}_stem}.cpp")
    message(SEND_ERROR "${source} names ${name}")
  endif()
endfunction()

foreach(source IN LISTS sources)
  file(READ "${ROOT}/${source}" text)
  foreach(register IN LISTS registers)
    check_register(${register} "${source}" "${text}")
  endforeach()
  if(text MATCHES "write16[ \t\r\n]*\\(" AND NOT source IN_LIST register_writers)
    message(SEND_ERROR "${source} writes a control register")
  endif()
endforeach()
foreach(register IN LISTS registers)
  if("${${register}_users}" STREQUAL "")
    message(SEND_ERROR
      "I${${register}_class} has no user: ToslinkPower is gone")
  endif()
endforeach()
