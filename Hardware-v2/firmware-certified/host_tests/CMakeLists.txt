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

add_library(boot_core
  ../components/boot_core/src/safe_image_scanner.cpp
  ../components/boot_core/src/slot_info.cpp
  ../components/boot_core/src/ota_target_selector.cpp
  ../components/boot_core/src/ota_session.cpp
  ../components/boot_core/src/self_test_report.cpp
  ../components/boot_core/src/boot_confirm_policy.cpp
  ../components/boot_core/src/heartbeat_monitor.cpp
  ../components/boot_core/src/boot_loop_guard.cpp
  ../components/boot_core/src/recovery_button_timeline.cpp)
target_include_directories(boot_core PUBLIC ../components/boot_core/include)

add_executable(safe_image_scanner_tests boot_core/safe_image_scanner_tests.cpp)
target_link_libraries(safe_image_scanner_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME safe_image_scanner_tests COMMAND safe_image_scanner_tests)

add_executable(boot_constants_tests boot_core/boot_constants_tests.cpp)
target_link_libraries(boot_constants_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME boot_constants_tests COMMAND boot_constants_tests)

add_executable(slot_info_tests boot_core/slot_info_tests.cpp)
target_link_libraries(slot_info_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME slot_info_tests COMMAND slot_info_tests)

add_executable(ota_target_selector_tests boot_core/ota_target_selector_tests.cpp)
target_link_libraries(ota_target_selector_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME ota_target_selector_tests COMMAND ota_target_selector_tests)

add_executable(ota_session_tests boot_core/ota_session_tests.cpp)
target_link_libraries(ota_session_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME ota_session_tests COMMAND ota_session_tests)

add_executable(self_test_report_tests boot_core/self_test_report_tests.cpp)
target_link_libraries(self_test_report_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME self_test_report_tests COMMAND self_test_report_tests)

add_executable(boot_confirm_policy_tests boot_core/boot_confirm_policy_tests.cpp)
target_link_libraries(boot_confirm_policy_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME boot_confirm_policy_tests COMMAND boot_confirm_policy_tests)

add_executable(heartbeat_monitor_tests boot_core/heartbeat_monitor_tests.cpp)
target_link_libraries(heartbeat_monitor_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME heartbeat_monitor_tests COMMAND heartbeat_monitor_tests)

add_executable(boot_loop_guard_tests boot_core/boot_loop_guard_tests.cpp)
target_link_libraries(boot_loop_guard_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME boot_loop_guard_tests COMMAND boot_loop_guard_tests)

add_executable(recovery_button_timeline_tests
  boot_core/recovery_button_timeline_tests.cpp)
target_link_libraries(recovery_button_timeline_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME recovery_button_timeline_tests
  COMMAND recovery_button_timeline_tests)

add_library(commands INTERFACE)
target_include_directories(commands INTERFACE ../components/commands/include)

add_library(ble_maint
  ../components/ble_maint/src/maintenance_password.cpp
  ../components/ble_maint/src/crc32.cpp
  ../components/ble_maint/src/srp_verifier_record.cpp
  ../components/ble_maint/src/password_set_policy.cpp
  ../components/ble_maint/src/brute_force_guard.cpp
  ../components/ble_maint/src/advertising_policy.cpp
  ../components/ble_maint/src/ble_command_filter.cpp)
target_include_directories(ble_maint PUBLIC ../components/ble_maint/include)
target_link_libraries(ble_maint PUBLIC commands)

add_executable(maintenance_password_tests
  ble_maint/maintenance_password_tests.cpp)
target_link_libraries(maintenance_password_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME maintenance_password_tests COMMAND maintenance_password_tests)

add_executable(crc32_tests ble_maint/crc32_tests.cpp)
target_link_libraries(crc32_tests PRIVATE ble_maint GTest::gtest_main)
add_test(NAME crc32_tests COMMAND crc32_tests)

add_executable(srp_verifier_record_tests ble_maint/srp_verifier_record_tests.cpp)
target_link_libraries(srp_verifier_record_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME srp_verifier_record_tests COMMAND srp_verifier_record_tests)

add_executable(password_set_policy_tests ble_maint/password_set_policy_tests.cpp)
target_link_libraries(password_set_policy_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME password_set_policy_tests COMMAND password_set_policy_tests)

add_executable(brute_force_guard_tests ble_maint/brute_force_guard_tests.cpp)
target_link_libraries(brute_force_guard_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME brute_force_guard_tests COMMAND brute_force_guard_tests)

add_executable(advertising_policy_tests ble_maint/advertising_policy_tests.cpp)
target_link_libraries(advertising_policy_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME advertising_policy_tests COMMAND advertising_policy_tests)

add_executable(ble_command_filter_tests ble_maint/ble_command_filter_tests.cpp)
target_link_libraries(ble_command_filter_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME ble_command_filter_tests COMMAND ble_command_filter_tests)

add_executable(command_rules_tests commands/command_rules_tests.cpp)
target_link_libraries(command_rules_tests PRIVATE commands GTest::gtest_main)
add_test(NAME command_rules_tests COMMAND command_rules_tests)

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
