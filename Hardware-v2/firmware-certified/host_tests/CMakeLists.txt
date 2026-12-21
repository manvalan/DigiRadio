# Tests that run on the build machine, without ESP-IDF.
cmake_minimum_required(VERSION 3.22)
project(digiradio_host_tests CXX)

set(CMAKE_CXX_STANDARD 23)
enable_testing()

include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG 52eb8108c5bdec04579160ae17225d66034bd723)
FetchContent_MakeAvailable(googletest)

add_library(core ../components/core/src/identity.cpp)
target_include_directories(core PUBLIC ../components/core/include)

add_executable(core_tests core_tests.cpp)
target_link_libraries(core_tests PRIVATE core GTest::gtest_main)
add_test(NAME core_tests COMMAND core_tests)

add_library(boot_core ../components/boot_core/src/safe_image_scanner.cpp)
target_include_directories(boot_core PUBLIC ../components/boot_core/include)

add_executable(safe_image_scanner_tests boot_core/safe_image_scanner_tests.cpp)
target_link_libraries(safe_image_scanner_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME safe_image_scanner_tests COMMAND safe_image_scanner_tests)

add_executable(boot_constants_tests boot_core/boot_constants_tests.cpp)
target_link_libraries(boot_constants_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME boot_constants_tests COMMAND boot_constants_tests)

add_test(NAME partitions_match_firmware
  COMMAND ${CMAKE_COMMAND} -E compare_files
          ${CMAKE_CURRENT_SOURCE_DIR}/../partitions.csv
          ${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/partitions.csv)

include(../cmake/FetchRules.cmake)
uses_rules_fetch("${CMAKE_CURRENT_SOURCE_DIR}/..")
execute_process(COMMAND uses-certifier cmake-module
                OUTPUT_VARIABLE USES_CERTIFIER_MODULE
                OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY)
include(${USES_CERTIFIER_MODULE})
uses_certifier_check(PROJECT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")
