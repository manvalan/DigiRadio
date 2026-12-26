# DigiRadio v2 recovery image: an app of its own inside the certified tree.
# It shares the partition table, the toolchain pin, the rules and the
# certificate of the production, and none of the production components.
cmake_minimum_required(VERSION 3.22)

set(CERTIFIED_DIR "${CMAKE_CURRENT_LIST_DIR}/..")
include("${CERTIFIED_DIR}/cmake/FetchRules.cmake")
uses_rules_fetch("${CERTIFIED_DIR}")

# Same pinned submodule as the production (see ../../third_party/README.md).
set(ENV{IDF_COMPONENT_MANAGER} 0)
set(DIGIRADIO_MDNS
    "${CERTIFIED_DIR}/../third_party/esp-protocols/components/mdns")
if(NOT EXISTS "${DIGIRADIO_MDNS}/CMakeLists.txt")
    message(FATAL_ERROR "mdns missing: run "
        "'git submodule update --init Hardware-v2/third_party/esp-protocols'")
endif()
set(EXTRA_COMPONENT_DIRS "${DIGIRADIO_MDNS}")
file(STRINGS "${CERTIFIED_DIR}/version.txt" PROJECT_VER LIMIT_COUNT 1)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(digiradio_recovery)
include("${CERTIFIED_DIR}/cmake/ToolchainGuard.cmake")
digiradio_require_idf_version()
digiradio_check_elf_arch()
idf_build_set_property(CXX_COMPILE_OPTIONS "-std=gnu++23" APPEND)

execute_process(COMMAND uses-certifier cmake-module
                OUTPUT_VARIABLE USES_CERTIFIER_MODULE
                OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY)
include(${USES_CERTIFIER_MODULE})
uses_certifier_check(PROJECT_DIR "${CERTIFIED_DIR}" MIN_LEVEL gold)

# Fails the build when the image does not leave room in its slot.
add_custom_target(recovery_size_check ALL
    COMMAND ${CMAKE_COMMAND}
            -DBIN=${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}.bin
            -DPARTITIONS=${CERTIFIED_DIR}/partitions.csv
            -P "${CMAKE_CURRENT_LIST_DIR}/size_check.cmake"
    DEPENDS gen_project_binary
    VERBATIM)
