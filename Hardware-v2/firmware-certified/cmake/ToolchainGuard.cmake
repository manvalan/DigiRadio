# Toolchain guard of the certified firmware.
#
# The boards carry ESP32-S31 v0.0. ESP-IDF 6.1.1 compiles that target with
# the B (zba, zbb, zbs) and Zc (zcb, zcmp, zcmt) extensions; such an image
# stops before app_main on the boards (reset by the bootloader RTC watchdog,
# board 1, 23/12). The build therefore pins ESP-IDF to the version in
# IDF_VERSION and fails when a built ELF declares any of those extensions.
# Decision of the Architetto, 23/12 10:25 UTC.

set(DIGIRADIO_ARCH_CHECK_SCRIPT "${CMAKE_CURRENT_LIST_DIR}/check_elf_arch.cmake")
# Next to this folder, so that every app of the tree reads the same pin.
set(DIGIRADIO_IDF_VERSION_FILE "${CMAKE_CURRENT_LIST_DIR}/../IDF_VERSION")

# Fails the configuration unless ESP-IDF is exactly the pinned version.
function(digiradio_require_idf_version)
    file(STRINGS "${DIGIRADIO_IDF_VERSION_FILE}" _pinned LIMIT_COUNT 1)
    string(STRIP "${_pinned}" _pinned)
    set(_running "${IDF_VERSION_MAJOR}.${IDF_VERSION_MINOR}.${IDF_VERSION_PATCH}")
    if(NOT _running STREQUAL _pinned)
        message(FATAL_ERROR "ESP-IDF ${_running} is not the pinned ${_pinned} "
            "(see IDF_VERSION and cmake/ToolchainGuard.cmake)")
    endif()
endfunction()

# Checks the app ELF after the link and the bootloader ELF after its build.
function(digiradio_check_elf_arch)
    string(REGEX REPLACE "gcc$" "readelf" _readelf "${CMAKE_C_COMPILER}")
    set(_app "${CMAKE_PROJECT_NAME}.elf")
    add_custom_command(TARGET ${_app} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -DELF=$<TARGET_FILE:${_app}>
                -DREADELF=${_readelf} -P "${DIGIRADIO_ARCH_CHECK_SCRIPT}"
        VERBATIM)
    add_custom_target(digiradio_bootloader_arch ALL
        COMMAND ${CMAKE_COMMAND} -DELF=${CMAKE_BINARY_DIR}/bootloader/bootloader.elf
                -DREADELF=${_readelf} -P "${DIGIRADIO_ARCH_CHECK_SCRIPT}"
        DEPENDS bootloader
        VERBATIM)
endfunction()
