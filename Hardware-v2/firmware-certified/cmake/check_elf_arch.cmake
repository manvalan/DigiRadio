# Fails when the ELF declares a RISC-V extension the S31 v0.0 boards do not
# run. Called by cmake/ToolchainGuard.cmake with ELF and READELF.
execute_process(COMMAND "${READELF}" -A "${ELF}"
                OUTPUT_VARIABLE _attributes
                RESULT_VARIABLE _status)
if(NOT _status EQUAL 0)
    message(FATAL_ERROR "readelf failed on ${ELF}")
endif()
string(REGEX MATCH "Tag_RISCV_arch: \"[^\"]*\"" _arch "${_attributes}")
if(_arch STREQUAL "")
    message(FATAL_ERROR "no Tag_RISCV_arch in ${ELF}")
endif()
if(_arch MATCHES "_(b|zba|zbb|zbs|zcb|zcmp|zcmt)[0-9]")
    message(FATAL_ERROR "${ELF}: ${_arch} uses extensions the ESP32-S31 "
        "v0.0 boards do not run (b, zba, zbb, zbs, zcb, zcmp, zcmt)")
endif()
message(STATUS "Arch check OK: ${ELF}")
