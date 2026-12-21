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
  ../components/boot_core/src/recovery_button_timeline.cpp
  ../components/boot_core/src/reset_reason.cpp
  ../components/boot_core/src/secret.cpp
  ../components/boot_core/src/wifi_credentials.cpp
  ../components/boot_core/src/wifi_credential_record.cpp
  ../components/boot_core/src/fallback_credential_source.cpp
  ../components/boot_core/src/reconnect_policy.cpp
  ../components/boot_core/src/roam_policy.cpp
  ../components/boot_core/src/roaming_service.cpp
  ../components/boot_core/src/periodic_compose.cpp
  ../components/boot_core/src/ota_activity_sink.cpp
  ../components/boot_core/src/ble_status.cpp
  ../components/boot_core/src/health_render.cpp
  ../components/boot_core/src/json_writer.cpp
  ../components/boot_core/src/ota_endpoint.cpp
  ../components/boot_core/src/recovery_endpoint.cpp
  ../components/boot_core/src/health_endpoint.cpp
  ../components/boot_core/src/endpoint_response.cpp
  ../components/boot_core/src/safe_slot.cpp
  ../components/boot_core/src/confirm_cycle.cpp
  ../components/boot_core/src/application.cpp)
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

add_executable(reset_reason_tests boot_core/reset_reason_tests.cpp)
target_link_libraries(reset_reason_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME reset_reason_tests COMMAND reset_reason_tests)

add_executable(wifi_credentials_tests boot_core/wifi_credentials_tests.cpp)
target_link_libraries(wifi_credentials_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME wifi_credentials_tests COMMAND wifi_credentials_tests)

add_executable(wifi_credential_record_tests
  boot_core/wifi_credential_record_tests.cpp)
target_link_libraries(wifi_credential_record_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME wifi_credential_record_tests
  COMMAND wifi_credential_record_tests)

add_executable(fallback_credential_source_tests
  boot_core/fallback_credential_source_tests.cpp)
target_link_libraries(fallback_credential_source_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME fallback_credential_source_tests
  COMMAND fallback_credential_source_tests)

add_executable(reconnect_policy_tests boot_core/reconnect_policy_tests.cpp)
target_link_libraries(reconnect_policy_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME reconnect_policy_tests COMMAND reconnect_policy_tests)

add_executable(render_health_tests boot_core/render_health_tests.cpp)
target_include_directories(render_health_tests PRIVATE boot_core)
target_link_libraries(render_health_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME render_health_tests COMMAND render_health_tests)

add_executable(http_types_tests boot_core/http_types_tests.cpp)
target_link_libraries(http_types_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME http_types_tests COMMAND http_types_tests)

add_executable(http_constants_tests boot_core/http_constants_tests.cpp)
target_link_libraries(http_constants_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME http_constants_tests COMMAND http_constants_tests)

add_executable(ota_endpoint_tests boot_core/ota_endpoint_tests.cpp)
target_link_libraries(ota_endpoint_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME ota_endpoint_tests COMMAND ota_endpoint_tests)

add_executable(recovery_endpoint_tests boot_core/recovery_endpoint_tests.cpp)
target_link_libraries(recovery_endpoint_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME recovery_endpoint_tests COMMAND recovery_endpoint_tests)

add_executable(safe_slot_tests boot_core/safe_slot_tests.cpp)
target_link_libraries(safe_slot_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME safe_slot_tests COMMAND safe_slot_tests)

add_executable(health_endpoint_tests boot_core/health_endpoint_tests.cpp)
target_link_libraries(health_endpoint_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME health_endpoint_tests COMMAND health_endpoint_tests)

add_executable(confirm_cycle_tests boot_core/confirm_cycle_tests.cpp)
target_link_libraries(confirm_cycle_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME confirm_cycle_tests COMMAND confirm_cycle_tests)

add_executable(application_tests boot_core/application_tests.cpp)
target_link_libraries(application_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME application_tests COMMAND application_tests)

add_library(boot_shell_logic
  ../components/boot_shell/src/ota_subtypes.cpp
  ../components/boot_shell/src/idf_boot_state_query.cpp
  ../components/boot_shell/src/reset_cause.cpp
  ../components/boot_shell/src/idf_slot_table.cpp
  ../components/boot_shell/src/idf_ota_sink.cpp
  ../components/boot_shell/src/idf_boot_control.cpp
  ../components/boot_shell/src/nvs_reset_history.cpp
  ../components/boot_shell/src/idf_boot_button.cpp
  ../components/boot_shell/src/nvs_read_only_session.cpp
  ../components/boot_shell/src/safe_wifi_credentials.cpp
  ../components/boot_shell/src/nvs_blob_store.cpp
  ../components/boot_shell/src/nvs_wifi_prod_store.cpp
  ../components/boot_shell/src/wifi_station.cpp
  ../components/boot_shell/src/esp_wifi_roaming.cpp
  ../components/boot_shell/src/endpoint_route.cpp
  ../components/boot_shell/src/upload_route.cpp
  ../components/boot_shell/src/exchange_body_reader.cpp
  ../components/boot_shell/src/http_server.cpp
  ../components/boot_shell/src/health_probe.cpp
  ../components/boot_shell/src/http_answer.cpp
  ../components/boot_shell/src/http_status_line.cpp
  ../components/boot_shell/src/clock_adapter.cpp
  ../components/boot_shell/src/delay_adapter.cpp
  ../components/boot_shell/src/permanent_run.cpp
  ../components/boot_shell/src/board_health_source.cpp
  ../components/boot_shell/src/self_test_runner.cpp
  ../components/boot_shell/src/confirm_task.cpp
  ../components/boot_shell/src/periodic_task.cpp
  ../components/boot_shell/src/health_bridge.cpp)
target_include_directories(boot_shell_logic PUBLIC
  ../components/boot_shell/include)
target_link_libraries(boot_shell_logic PUBLIC boot_core)

add_library(boot_shell_fakes
  boot_shell/fake_flash.cpp
  boot_shell/fake_esp_ota_api.cpp
  boot_shell/fake_esp_nvs_api.cpp
  boot_shell/fake_esp_board.cpp
  boot_shell/fake_esp_wifi_api.cpp
  boot_shell/fake_esp_http_api.cpp
  boot_shell/scripted_slot_table.cpp
  boot_shell/fake_timing_apis.cpp
  boot_shell/board_rigs.cpp)
target_include_directories(boot_shell_fakes PUBLIC boot_shell)
target_link_libraries(boot_shell_fakes PUBLIC boot_shell_logic GTest::gtest)

add_executable(ota_subtypes_tests boot_shell/ota_subtypes_tests.cpp)
target_link_libraries(ota_subtypes_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME ota_subtypes_tests COMMAND ota_subtypes_tests)

add_executable(reset_cause_tests boot_shell/reset_cause_tests.cpp)
target_link_libraries(reset_cause_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME reset_cause_tests COMMAND reset_cause_tests)

add_executable(idf_boot_state_query_tests boot_shell/idf_boot_state_query_tests.cpp)
target_link_libraries(idf_boot_state_query_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME idf_boot_state_query_tests COMMAND idf_boot_state_query_tests)

add_executable(idf_slot_table_tests boot_shell/idf_slot_table_tests.cpp)
target_link_libraries(idf_slot_table_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_slot_table_tests COMMAND idf_slot_table_tests)

add_executable(idf_ota_sink_tests boot_shell/idf_ota_sink_tests.cpp)
target_link_libraries(idf_ota_sink_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_ota_sink_tests COMMAND idf_ota_sink_tests)

add_executable(idf_boot_control_tests boot_shell/idf_boot_control_tests.cpp)
target_link_libraries(idf_boot_control_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_boot_control_tests COMMAND idf_boot_control_tests)

add_executable(nvs_wifi_prod_store_tests
  boot_shell/nvs_wifi_prod_store_tests.cpp)
target_link_libraries(nvs_wifi_prod_store_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME nvs_wifi_prod_store_tests COMMAND nvs_wifi_prod_store_tests)

add_executable(nvs_reset_history_tests boot_shell/nvs_reset_history_tests.cpp)
target_link_libraries(nvs_reset_history_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_reset_history_tests COMMAND nvs_reset_history_tests)

add_executable(idf_boot_button_tests boot_shell/idf_boot_button_tests.cpp)
target_link_libraries(idf_boot_button_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_boot_button_tests COMMAND idf_boot_button_tests)

add_executable(esp_result_tests boot_shell/esp_result_tests.cpp)
target_link_libraries(esp_result_tests PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME esp_result_tests COMMAND esp_result_tests)

add_executable(safe_wifi_credentials_tests
  boot_shell/safe_wifi_credentials_tests.cpp)
target_link_libraries(safe_wifi_credentials_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME safe_wifi_credentials_tests COMMAND safe_wifi_credentials_tests)

add_executable(wifi_station_tests boot_shell/wifi_station_tests.cpp)
target_link_libraries(wifi_station_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME wifi_station_tests COMMAND wifi_station_tests)

add_executable(http_server_tests boot_shell/http_server_tests.cpp)
target_link_libraries(http_server_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME http_server_tests COMMAND http_server_tests)

add_executable(exchange_body_reader_tests
  boot_shell/exchange_body_reader_tests.cpp)
target_link_libraries(exchange_body_reader_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME exchange_body_reader_tests COMMAND exchange_body_reader_tests)

add_executable(health_probe_tests boot_shell/health_probe_tests.cpp)
target_link_libraries(health_probe_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME health_probe_tests COMMAND health_probe_tests)

add_executable(http_status_line_tests boot_shell/http_status_line_tests.cpp)
target_link_libraries(http_status_line_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME http_status_line_tests COMMAND http_status_line_tests)

add_executable(clock_adapter_tests boot_shell/clock_adapter_tests.cpp)
target_link_libraries(clock_adapter_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME clock_adapter_tests COMMAND clock_adapter_tests)
add_executable(delay_adapter_tests boot_shell/delay_adapter_tests.cpp)
target_link_libraries(delay_adapter_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME delay_adapter_tests COMMAND delay_adapter_tests)
add_executable(permanent_run_tests boot_shell/permanent_run_tests.cpp)
target_link_libraries(permanent_run_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME permanent_run_tests COMMAND permanent_run_tests)
add_executable(board_health_source_tests boot_shell/board_health_source_tests.cpp)
target_link_libraries(board_health_source_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME board_health_source_tests COMMAND board_health_source_tests)
add_executable(self_test_runner_tests boot_shell/self_test_runner_tests.cpp)
target_link_libraries(self_test_runner_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME self_test_runner_tests COMMAND self_test_runner_tests)
add_executable(nvs_blob_store_tests boot_shell/nvs_blob_store_tests.cpp)
target_link_libraries(nvs_blob_store_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME nvs_blob_store_tests COMMAND nvs_blob_store_tests)
add_executable(confirm_task_tests boot_shell/confirm_task_tests.cpp)
target_link_libraries(confirm_task_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME confirm_task_tests COMMAND confirm_task_tests)
add_executable(periodic_task_tests boot_shell/periodic_task_tests.cpp)
target_link_libraries(periodic_task_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME periodic_task_tests COMMAND periodic_task_tests)
add_executable(health_bridge_tests boot_shell/health_bridge_tests.cpp)
target_link_libraries(health_bridge_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME health_bridge_tests COMMAND health_bridge_tests)

add_library(commands INTERFACE)
target_include_directories(commands INTERFACE ../components/commands/include)

add_library(ble_maint
  ../components/ble_maint/src/maintenance_password.cpp
  ../components/ble_maint/src/crc32.cpp
  ../components/ble_maint/src/password_record.cpp
  ../components/ble_maint/src/password_set_policy.cpp
  ../components/ble_maint/src/brute_force_guard.cpp
  ../components/ble_maint/src/advertising_policy.cpp
  ../components/ble_maint/src/ble_command_filter.cpp
  ../components/ble_maint/src/wifi_set_request.cpp
  ../components/ble_maint/src/flat_json.cpp
  ../components/ble_maint/src/constant_time.cpp
  ../components/ble_maint/src/hash_password_check.cpp
  ../components/ble_maint/src/password_record_factory.cpp
  ../components/ble_maint/src/password_request.cpp
  ../components/ble_maint/src/password_answer.cpp
  ../components/ble_maint/src/physical_presence.cpp
  ../components/ble_maint/src/ble_command_router.cpp
  ../components/ble_maint/src/wifi_set_endpoint.cpp
  ../components/ble_maint/src/error_response.cpp
  ../components/ble_maint/src/ble_service.cpp
  ../components/ble_maint/src/session_gate.cpp
  ../components/ble_maint/src/ble_password_endpoint.cpp)
target_include_directories(ble_maint PUBLIC ../components/ble_maint/include)
target_link_libraries(ble_maint PUBLIC commands boot_core)

add_executable(maintenance_password_tests
  ble_maint/maintenance_password_tests.cpp)
target_link_libraries(maintenance_password_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME maintenance_password_tests COMMAND maintenance_password_tests)

add_executable(wifi_set_request_tests ble_maint/wifi_set_request_tests.cpp)
target_link_libraries(wifi_set_request_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME wifi_set_request_tests COMMAND wifi_set_request_tests)

add_executable(hash_password_check_tests
  ble_maint/hash_password_check_tests.cpp)
target_link_libraries(hash_password_check_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME hash_password_check_tests COMMAND hash_password_check_tests)

add_executable(password_record_factory_tests
  ble_maint/password_record_factory_tests.cpp)
target_link_libraries(password_record_factory_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME password_record_factory_tests
  COMMAND password_record_factory_tests)

add_executable(password_request_tests
  ble_maint/password_request_tests.cpp)
target_link_libraries(password_request_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME password_request_tests COMMAND password_request_tests)

add_executable(password_endpoint_tests
  ble_maint/password_endpoint_tests.cpp)
target_include_directories(password_endpoint_tests PRIVATE ble_maint)
target_link_libraries(password_endpoint_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME password_endpoint_tests COMMAND password_endpoint_tests)

add_executable(physical_presence_tests
  ble_maint/physical_presence_tests.cpp)
target_include_directories(physical_presence_tests PRIVATE ble_maint)
target_link_libraries(physical_presence_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME physical_presence_tests COMMAND physical_presence_tests)

add_executable(ble_command_router_tests
  ble_maint/ble_command_router_tests.cpp)
target_link_libraries(ble_command_router_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME ble_command_router_tests COMMAND ble_command_router_tests)

add_executable(wifi_set_endpoint_tests
  ble_maint/wifi_set_endpoint_tests.cpp)
target_link_libraries(wifi_set_endpoint_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME wifi_set_endpoint_tests COMMAND wifi_set_endpoint_tests)

add_executable(error_response_tests ble_maint/error_response_tests.cpp)
target_link_libraries(error_response_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME error_response_tests COMMAND error_response_tests)

add_executable(ble_service_tests ble_maint/ble_service_tests.cpp)
target_include_directories(ble_service_tests PRIVATE ble_maint)
target_link_libraries(ble_service_tests PRIVATE ble_maint GTest::gtest_main)
add_test(NAME ble_service_tests COMMAND ble_service_tests)

add_executable(session_gate_tests ble_maint/session_gate_tests.cpp)
target_include_directories(session_gate_tests PRIVATE ble_maint)
target_link_libraries(session_gate_tests PRIVATE ble_maint GTest::gtest_main)
add_test(NAME session_gate_tests COMMAND session_gate_tests)

add_executable(flat_json_tests ble_maint/flat_json_tests.cpp)
target_link_libraries(flat_json_tests PRIVATE ble_maint GTest::gtest_main)
add_test(NAME flat_json_tests COMMAND flat_json_tests)

add_library(ble_shell_logic
  ../components/ble_shell/src/nvs_password_store.cpp)
target_include_directories(ble_shell_logic PUBLIC
  ../components/ble_shell/include)
target_link_libraries(ble_shell_logic PUBLIC ble_maint boot_shell_logic)

add_executable(nvs_password_store_tests
  ble_shell/nvs_password_store_tests.cpp)
target_include_directories(nvs_password_store_tests PRIVATE ble_maint
  boot_shell)
target_link_libraries(nvs_password_store_tests PRIVATE ble_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_password_store_tests COMMAND nvs_password_store_tests)

add_executable(crc32_tests ble_maint/crc32_tests.cpp)
target_link_libraries(crc32_tests PRIVATE ble_maint GTest::gtest_main)
add_test(NAME crc32_tests COMMAND crc32_tests)

add_executable(password_record_tests ble_maint/password_record_tests.cpp)
target_link_libraries(password_record_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME password_record_tests COMMAND password_record_tests)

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

add_executable(ble_status_tests boot_core/ble_status_tests.cpp)
target_link_libraries(ble_status_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME ble_status_tests COMMAND ble_status_tests)

add_executable(roam_policy_tests boot_core/roam_policy_tests.cpp)
target_include_directories(roam_policy_tests PRIVATE boot_core)
target_link_libraries(roam_policy_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME roam_policy_tests COMMAND roam_policy_tests)

add_executable(roaming_service_tests boot_core/roaming_service_tests.cpp)
target_include_directories(roaming_service_tests PRIVATE boot_core)
target_link_libraries(roaming_service_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME roaming_service_tests COMMAND roaming_service_tests)

add_executable(periodic_compose_tests boot_core/periodic_compose_tests.cpp)
target_include_directories(periodic_compose_tests PRIVATE boot_core)
target_link_libraries(periodic_compose_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME periodic_compose_tests COMMAND periodic_compose_tests)

add_executable(ota_activity_sink_tests boot_core/ota_activity_sink_tests.cpp)
target_link_libraries(ota_activity_sink_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME ota_activity_sink_tests COMMAND ota_activity_sink_tests)

add_executable(esp_wifi_roaming_tests boot_shell/esp_wifi_roaming_tests.cpp)
target_include_directories(esp_wifi_roaming_tests PRIVATE boot_core)
target_link_libraries(esp_wifi_roaming_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME esp_wifi_roaming_tests COMMAND esp_wifi_roaming_tests)

add_executable(sta_join_settings_tests boot_core/sta_join_settings_tests.cpp)
target_link_libraries(sta_join_settings_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME sta_join_settings_tests COMMAND sta_join_settings_tests)

add_library(platform_core
  ../components/platform_core/src/platform_core.cpp)
target_include_directories(platform_core PUBLIC
  ../components/platform_core/include)

add_executable(board_constants_tests platform_core/board_constants_tests.cpp)
target_link_libraries(board_constants_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME board_constants_tests COMMAND board_constants_tests)

add_executable(gpio_pin_tests platform_core/gpio_pin_tests.cpp)
target_link_libraries(gpio_pin_tests PRIVATE platform_core GTest::gtest_main)
add_test(NAME gpio_pin_tests COMMAND gpio_pin_tests)

add_executable(i2c_bus_tests platform_core/i2c_bus_tests.cpp)
target_link_libraries(i2c_bus_tests PRIVATE platform_core GTest::gtest_main)
add_test(NAME i2c_bus_tests COMMAND i2c_bus_tests)

add_executable(spi_device_tests platform_core/spi_device_tests.cpp)
target_link_libraries(spi_device_tests PRIVATE platform_core GTest::gtest_main)
add_test(NAME spi_device_tests COMMAND spi_device_tests)

add_executable(uart_tests platform_core/uart_tests.cpp)
target_link_libraries(uart_tests PRIVATE platform_core GTest::gtest_main)
add_test(NAME uart_tests COMMAND uart_tests)

include(../cmake/FetchRules.cmake)
uses_rules_fetch("${CMAKE_CURRENT_SOURCE_DIR}/..")
execute_process(COMMAND uses-certifier cmake-module
                OUTPUT_VARIABLE USES_CERTIFIER_MODULE
                OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY)
include(${USES_CERTIFIER_MODULE})
uses_certifier_check(PROJECT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_library(bt1058
  ../components/bt1058/src/bt_at_line.cpp
  ../components/bt1058/src/bt_device_name.cpp)
target_include_directories(bt1058 PUBLIC ../components/bt1058/include)

add_executable(bt_at_line_tests bt1058/bt_at_line_tests.cpp)
target_link_libraries(bt_at_line_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_at_line_tests COMMAND bt_at_line_tests)

add_library(radio_core
  ../components/radio_core/src/si_command.cpp
  ../components/radio_core/src/si_reply.cpp
  ../components/radio_core/src/dab_channel.cpp
  ../components/radio_core/src/command_bytes.cpp
  ../components/radio_core/src/dab_command.cpp
  ../components/radio_core/src/reply_bytes.cpp
  ../components/radio_core/src/dab_signal.cpp
  ../components/radio_core/src/dab_service_list.cpp
  ../components/radio_core/src/fm_frequency.cpp
  ../components/radio_core/src/fm_command.cpp
  ../components/radio_core/src/fm_signal.cpp
  ../components/radio_core/src/image_verifier.cpp
  ../components/radio_core/src/store_image_source.cpp
  ../components/radio_core/src/image_store_header.cpp
  ../components/radio_core/src/image_crc32.cpp
  ../components/radio_core/src/si_read.cpp
  ../components/radio_core/src/cts_waiter.cpp
  ../components/radio_core/src/si_transport.cpp
  ../components/radio_core/src/radio_error_name.cpp
  ../components/radio_core/src/boot_state.cpp
  ../components/radio_core/src/boot_deadline.cpp
  ../components/radio_core/src/image_streamer.cpp
  ../components/radio_core/src/boot_parts.cpp
  ../components/radio_core/src/boot_loader.cpp
  ../components/radio_core/src/boot_sequence.cpp
  ../components/radio_core/src/dab_tuner.cpp
  ../components/radio_core/src/fm_tuner.cpp
  ../components/radio_core/src/tuner_link.cpp
  ../components/radio_core/src/stc_waiter.cpp
  ../components/radio_core/src/boot_status.cpp
  ../components/radio_core/src/health_box.cpp
  ../components/radio_core/src/radio_service.cpp
  ../components/radio_core/src/command_runner.cpp
  ../components/radio_core/src/band_switch.cpp
  ../components/radio_core/src/radio_tuners.cpp
  ../components/radio_core/src/store_inspector.cpp)
target_include_directories(radio_core PUBLIC ../components/radio_core/include)
target_link_libraries(radio_core PUBLIC platform_core)

add_executable(si_command_tests radio_core/si_command_tests.cpp)
target_include_directories(si_command_tests PRIVATE radio_core)
target_link_libraries(si_command_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME si_command_tests COMMAND si_command_tests)






add_executable(si_reply_tests radio_core/si_reply_tests.cpp)
target_include_directories(si_reply_tests PRIVATE radio_core)
target_link_libraries(si_reply_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME si_reply_tests COMMAND si_reply_tests)

add_executable(dab_channel_tests radio_core/dab_channel_tests.cpp)
target_include_directories(dab_channel_tests PRIVATE radio_core)
target_link_libraries(dab_channel_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_channel_tests COMMAND dab_channel_tests)

add_executable(dab_command_tests radio_core/dab_command_tests.cpp)
target_include_directories(dab_command_tests PRIVATE radio_core)
target_link_libraries(dab_command_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_command_tests COMMAND dab_command_tests)

add_executable(dab_signal_tests radio_core/dab_signal_tests.cpp)
target_include_directories(dab_signal_tests PRIVATE radio_core)
target_link_libraries(dab_signal_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_signal_tests COMMAND dab_signal_tests)

add_executable(dab_service_list_tests radio_core/dab_service_list_tests.cpp)
target_include_directories(dab_service_list_tests PRIVATE radio_core)
target_link_libraries(dab_service_list_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_service_list_tests COMMAND dab_service_list_tests)

add_executable(fm_frequency_tests radio_core/fm_frequency_tests.cpp)
target_include_directories(fm_frequency_tests PRIVATE radio_core)
target_link_libraries(fm_frequency_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_frequency_tests COMMAND fm_frequency_tests)

add_executable(fm_command_tests radio_core/fm_command_tests.cpp)
target_include_directories(fm_command_tests PRIVATE radio_core)
target_link_libraries(fm_command_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_command_tests COMMAND fm_command_tests)

add_executable(fm_signal_tests radio_core/fm_signal_tests.cpp)
target_include_directories(fm_signal_tests PRIVATE radio_core)
target_link_libraries(fm_signal_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_signal_tests COMMAND fm_signal_tests)

add_executable(image_store_layout_tests radio_core/image_store_layout_tests.cpp)
target_include_directories(image_store_layout_tests PRIVATE radio_core)
target_link_libraries(image_store_layout_tests PRIVATE radio_core
  GTest::gtest_main)
target_compile_definitions(image_store_layout_tests PRIVATE
  PARTITIONS_CSV="${CMAKE_CURRENT_SOURCE_DIR}/../partitions.csv")
add_test(NAME image_store_layout_tests COMMAND image_store_layout_tests)

add_executable(image_crc32_tests radio_core/image_crc32_tests.cpp)
target_include_directories(image_crc32_tests PRIVATE radio_core)
target_link_libraries(image_crc32_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME image_crc32_tests COMMAND image_crc32_tests)

add_executable(image_store_header_tests radio_core/image_store_header_tests.cpp)
target_include_directories(image_store_header_tests PRIVATE radio_core)
target_link_libraries(image_store_header_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME image_store_header_tests COMMAND image_store_header_tests)

add_executable(store_image_source_tests radio_core/store_image_source_tests.cpp)
target_include_directories(store_image_source_tests PRIVATE radio_core)
target_link_libraries(store_image_source_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME store_image_source_tests COMMAND store_image_source_tests)

add_executable(image_verifier_tests radio_core/image_verifier_tests.cpp)
target_include_directories(image_verifier_tests PRIVATE radio_core)
target_link_libraries(image_verifier_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME image_verifier_tests COMMAND image_verifier_tests)

add_executable(cts_waiter_tests radio_core/cts_waiter_tests.cpp)
target_include_directories(cts_waiter_tests PRIVATE radio_core platform_core)
target_link_libraries(cts_waiter_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME cts_waiter_tests COMMAND cts_waiter_tests)

add_executable(si_transport_tests radio_core/si_transport_tests.cpp)
target_include_directories(si_transport_tests PRIVATE radio_core)
target_link_libraries(si_transport_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME si_transport_tests COMMAND si_transport_tests)

add_executable(radio_error_name_tests radio_core/radio_error_name_tests.cpp)
target_link_libraries(radio_error_name_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME radio_error_name_tests COMMAND radio_error_name_tests)

add_executable(radio_health_tests radio_core/radio_health_tests.cpp)
target_link_libraries(radio_health_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME radio_health_tests COMMAND radio_health_tests)

add_library(radio_health
  ../components/radio_health/src/health_member.cpp
  ../components/radio_health/src/health_with_radio.cpp
  ../components/radio_health/src/store_member.cpp)
target_include_directories(radio_health PUBLIC
  ../components/radio_health/include)
target_link_libraries(radio_health PUBLIC boot_core radio_core)

add_executable(health_member_tests radio_health/health_member_tests.cpp)
target_include_directories(health_member_tests PRIVATE radio_core)
target_link_libraries(health_member_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME health_member_tests COMMAND health_member_tests)

add_executable(health_with_radio_tests
  radio_health/health_with_radio_tests.cpp)
target_include_directories(health_with_radio_tests PRIVATE radio_core)
target_link_libraries(health_with_radio_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME health_with_radio_tests COMMAND health_with_radio_tests)

add_executable(ble_status_size_tests
  radio_health/ble_status_size_tests.cpp)
target_include_directories(ble_status_size_tests PRIVATE radio_core ../main)
target_link_libraries(ble_status_size_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME ble_status_size_tests COMMAND ble_status_size_tests)

add_executable(store_inspector_tests radio_core/store_inspector_tests.cpp)
target_link_libraries(store_inspector_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME store_inspector_tests COMMAND store_inspector_tests)

add_executable(store_member_tests radio_health/store_member_tests.cpp)
target_include_directories(store_member_tests PRIVATE radio_core)
target_link_libraries(store_member_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME store_member_tests COMMAND store_member_tests)

add_executable(boot_state_tests radio_core/boot_state_tests.cpp)
target_link_libraries(boot_state_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME boot_state_tests COMMAND boot_state_tests)

add_executable(image_streamer_tests radio_core/image_streamer_tests.cpp)
target_include_directories(image_streamer_tests PRIVATE radio_core)
target_link_libraries(image_streamer_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME image_streamer_tests COMMAND image_streamer_tests)

add_executable(boot_image_tests radio_core/boot_image_tests.cpp)
target_include_directories(boot_image_tests PRIVATE radio_core)
target_link_libraries(boot_image_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME boot_image_tests COMMAND boot_image_tests)

add_executable(boot_sequence_tests radio_core/boot_sequence_tests.cpp)
target_include_directories(boot_sequence_tests PRIVATE radio_core)
target_link_libraries(boot_sequence_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME boot_sequence_tests COMMAND boot_sequence_tests)

add_executable(boot_failure_tests radio_core/boot_failure_tests.cpp)
target_include_directories(boot_failure_tests PRIVATE radio_core)
target_link_libraries(boot_failure_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME boot_failure_tests COMMAND boot_failure_tests)

add_executable(stc_ack_tests radio_core/stc_ack_tests.cpp)
target_link_libraries(stc_ack_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME stc_ack_tests COMMAND stc_ack_tests)

add_executable(boot_status_tests radio_core/boot_status_tests.cpp)
target_include_directories(boot_status_tests PRIVATE radio_core)
target_link_libraries(boot_status_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME boot_status_tests COMMAND boot_status_tests)

add_executable(stc_waiter_tests radio_core/stc_waiter_tests.cpp)
target_include_directories(stc_waiter_tests PRIVATE radio_core)
target_link_libraries(stc_waiter_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME stc_waiter_tests COMMAND stc_waiter_tests)

add_executable(fm_tuner_tests radio_core/fm_tuner_tests.cpp)
target_include_directories(fm_tuner_tests PRIVATE radio_core)
target_link_libraries(fm_tuner_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_tuner_tests COMMAND fm_tuner_tests)

add_executable(dab_tuner_tests radio_core/dab_tuner_tests.cpp)
target_include_directories(dab_tuner_tests PRIVATE radio_core)
target_link_libraries(dab_tuner_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_tuner_tests COMMAND dab_tuner_tests)

add_executable(dab_tuner_list_tests radio_core/dab_tuner_list_tests.cpp)
target_include_directories(dab_tuner_list_tests PRIVATE radio_core)
target_link_libraries(dab_tuner_list_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME dab_tuner_list_tests COMMAND dab_tuner_list_tests)

add_executable(health_box_tests radio_core/health_box_tests.cpp)
target_link_libraries(health_box_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME health_box_tests COMMAND health_box_tests)

add_executable(radio_service_tests radio_core/radio_service_tests.cpp)
target_include_directories(radio_service_tests PRIVATE radio_core)
target_link_libraries(radio_service_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME radio_service_tests COMMAND radio_service_tests)

add_executable(radio_service_dab_tests
  radio_core/radio_service_dab_tests.cpp)
target_include_directories(radio_service_dab_tests PRIVATE radio_core)
find_package(Threads REQUIRED)
target_link_libraries(radio_service_dab_tests PRIVATE radio_core
  GTest::gtest_main Threads::Threads)
add_test(NAME radio_service_dab_tests COMMAND radio_service_dab_tests)

add_library(radio_shell_logic
  ../components/radio_shell/src/radio_clock.cpp
  ../components/radio_shell/src/radio_delay.cpp
  ../components/radio_shell/src/store_flash_reader.cpp)
target_include_directories(radio_shell_logic PUBLIC
  ../components/radio_shell/include)
target_link_libraries(radio_shell_logic PUBLIC radio_core boot_shell_logic)

add_executable(radio_clock_tests radio_shell/radio_clock_tests.cpp)
target_link_libraries(radio_clock_tests PRIVATE radio_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME radio_clock_tests COMMAND radio_clock_tests)

add_executable(radio_delay_tests radio_shell/radio_delay_tests.cpp)
target_link_libraries(radio_delay_tests PRIVATE radio_shell_logic
  GTest::gtest_main)
add_test(NAME radio_delay_tests COMMAND radio_delay_tests)

add_executable(store_flash_reader_tests
  radio_shell/store_flash_reader_tests.cpp)
target_link_libraries(store_flash_reader_tests PRIVATE radio_shell_logic
  GTest::gtest_main)
add_test(NAME store_flash_reader_tests COMMAND store_flash_reader_tests)
