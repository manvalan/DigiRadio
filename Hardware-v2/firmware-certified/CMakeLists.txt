# DigiRadio v2 certified firmware: every source must match its certificate
# or the build stops (uses-certifier check runs before any target).
cmake_minimum_required(VERSION 3.22)

include(cmake/FetchRules.cmake)
uses_rules_fetch("${CMAKE_SOURCE_DIR}")

# Third-party components live outside the certified tree, pinned by
# git submodule (see ../third_party/README.md). The component manager is
# off: nothing is downloaded and no managed_components folder appears
# inside the certified sources.
set(ENV{IDF_COMPONENT_MANAGER} 0)
set(DIGIRADIO_THIRD_PARTY "${CMAKE_SOURCE_DIR}/../third_party")
set(DIGIRADIO_MDNS "${DIGIRADIO_THIRD_PARTY}/esp-protocols/components/mdns")
if(NOT EXISTS "${DIGIRADIO_MDNS}/CMakeLists.txt")
    message(FATAL_ERROR "mdns missing: run "
        "'git submodule update --init Hardware-v2/third_party/esp-protocols'")
endif()
set(DIGIRADIO_LITTLEFS "${DIGIRADIO_THIRD_PARTY}/esp_littlefs")
if(NOT EXISTS "${DIGIRADIO_LITTLEFS}/src/littlefs/lfs.c")
    message(FATAL_ERROR "esp_littlefs missing: run 'git submodule update "
        "--init --recursive Hardware-v2/third_party/esp_littlefs'")
endif()
set(EXTRA_COMPONENT_DIRS "${DIGIRADIO_MDNS}" "${DIGIRADIO_LITTLEFS}")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# The trial image of the Si4684 settings: see main/trial_build.cmake. Off,
# the build is the one of the release, version.txt untouched.
option(DIGIRADIO_TRIAL_RADIO "Trial image of the Si4684, never released" OFF)
include(main/trial_build.cmake)
digiradio_check_trial("${DIGIRADIO_TRIAL_RADIO}" "${DIGIRADIO_TEST_BUILD}")
if(DIGIRADIO_TRIAL_RADIO)
    file(STRINGS "${CMAKE_SOURCE_DIR}/version.txt" digiradio_base_version
         LIMIT_COUNT 1)
    digiradio_trial_version("${digiradio_base_version}" ON PROJECT_VER)
    idf_build_set_property(COMPILE_DEFINITIONS "DIGIRADIO_TRIAL_RADIO=1"
                           APPEND)
endif()
project(digiradio_certified)
include(cmake/ToolchainGuard.cmake)
digiradio_require_idf_version()
digiradio_check_elf_arch()
idf_build_set_property(CXX_COMPILE_OPTIONS "-std=gnu++23" APPEND)

execute_process(COMMAND uses-certifier cmake-module
                OUTPUT_VARIABLE USES_CERTIFIER_MODULE
                OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY)
include(${USES_CERTIFIER_MODULE})
uses_certifier_check(MIN_LEVEL gold)
