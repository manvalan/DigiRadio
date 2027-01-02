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
# esp_tinyusb 3.0.1 with its TinyUSB 0.21.0, as Espressif ships them: the
# stack that enumerated at 480 Mbit/s on board 2 (elementi/usb-otg.md).
set(DIGIRADIO_TINYUSB "${DIGIRADIO_THIRD_PARTY}/esp-usb/device/esp_tinyusb")
if(NOT EXISTS "${DIGIRADIO_TINYUSB}/tinyusb/src/tusb.c")
    message(FATAL_ERROR "esp_tinyusb missing: run 'git submodule update "
        "--init --recursive Hardware-v2/third_party/esp-usb'")
endif()
set(EXTRA_COMPONENT_DIRS "${DIGIRADIO_MDNS}" "${DIGIRADIO_LITTLEFS}"
    "${DIGIRADIO_TINYUSB}")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# The BLE trial image, never released: see cmake/TrialBle.cmake.
option(DIGIRADIO_TRIAL_BLE "BLE trial image, never released" OFF)
include(cmake/TrialBle.cmake)
digiradio_check_trial_ble("${DIGIRADIO_TRIAL_BLE}" "${DIGIRADIO_TEST_BUILD}")
if(DIGIRADIO_TRIAL_BLE)
    digiradio_trial_version("${CMAKE_CURRENT_LIST_DIR}/version.txt"
        PROJECT_VER)
    idf_build_set_property(COMPILE_DEFINITIONS "DIGIRADIO_TRIAL_BLE" APPEND)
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
