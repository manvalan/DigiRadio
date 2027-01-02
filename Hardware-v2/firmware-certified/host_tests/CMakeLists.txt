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

# The IDF build fails on omitted members; fail here too (googletest is above,
# so it keeps its own flags).
add_compile_options(-Wextra -Werror=missing-field-initializers)

# A read past a span, an array or a view stops the test that makes it: a
# length check taken away would otherwise still give the right result.
add_compile_definitions(_GLIBCXX_ASSERTIONS)

add_library(core
  ../components/core/src/identity.cpp
  ../components/core/src/firmware_version.cpp
  ../components/core/src/crc32.cpp
  ../components/core/src/json/token.cpp
  ../components/core/src/json/number.cpp
  ../components/core/src/json/recognize.cpp
  ../components/core/src/json/utf8.cpp
  ../components/core/src/json/escape.cpp
  ../components/core/src/json/string.cpp
  ../components/core/src/json/value_scanner.cpp
  ../components/core/src/json/names.cpp
  ../components/core/src/little_endian.cpp
  ../components/core/src/eq_stage.cpp
  ../components/core/src/sound_profile.cpp)
target_include_directories(core PUBLIC ../components/core/include)

add_executable(core_tests core_tests.cpp)
target_link_libraries(core_tests PRIVATE core GTest::gtest_main)
add_test(NAME core_tests COMMAND core_tests)

add_executable(units_tests core/units_tests.cpp)
target_link_libraries(units_tests PRIVATE core GTest::gtest_main)
add_test(NAME units_tests COMMAND units_tests)

add_executable(point_tests core/point_tests.cpp)
target_link_libraries(point_tests PRIVATE core GTest::gtest_main)
add_test(NAME point_tests COMMAND point_tests)

add_executable(clock_ports_tests core/clock_ports_tests.cpp)
target_link_libraries(clock_ports_tests PRIVATE core GTest::gtest_main)
add_test(NAME clock_ports_tests COMMAND clock_ports_tests)

add_executable(bounded_tests core/bounded_tests.cpp)
target_link_libraries(bounded_tests PRIVATE core GTest::gtest_main)
add_test(NAME bounded_tests COMMAND bounded_tests)

add_executable(ids_tests core/ids_tests.cpp)
target_link_libraries(ids_tests PRIVATE core GTest::gtest_main)
add_test(NAME ids_tests COMMAND ids_tests)

add_executable(gpio_i2c_tests core/gpio_i2c_tests.cpp)
target_link_libraries(gpio_i2c_tests PRIVATE core GTest::gtest_main)
add_test(NAME gpio_i2c_tests COMMAND gpio_i2c_tests)

add_executable(values_tests core/values_tests.cpp)
target_link_libraries(values_tests PRIVATE core GTest::gtest_main)
add_test(NAME values_tests COMMAND values_tests)

add_executable(core_functions_tests core/functions_tests.cpp)
target_link_libraries(core_functions_tests PRIVATE core GTest::gtest_main)
add_test(NAME core_functions_tests COMMAND core_functions_tests)

add_executable(secret_tests core/secret_tests.cpp)
target_link_libraries(secret_tests PRIVATE core GTest::gtest_main)
add_test(NAME secret_tests COMMAND secret_tests)

add_executable(firmware_version_tests core/firmware_version_tests.cpp)
target_link_libraries(firmware_version_tests PRIVATE core GTest::gtest_main)
add_test(NAME firmware_version_tests COMMAND firmware_version_tests)
add_executable(core_crc32_tests core_crc32_tests.cpp)
target_link_libraries(core_crc32_tests PRIVATE core GTest::gtest_main)
add_test(NAME core_crc32_tests COMMAND core_crc32_tests)

add_executable(core_little_endian_tests core_little_endian_tests.cpp)
target_link_libraries(core_little_endian_tests PRIVATE core GTest::gtest_main)
add_test(NAME core_little_endian_tests COMMAND core_little_endian_tests)

add_executable(flash_map_tests core/flash_map_tests.cpp)
target_link_libraries(flash_map_tests PRIVATE core GTest::gtest_main)
target_compile_definitions(flash_map_tests PRIVATE
  PARTITIONS_CSV="${CMAKE_CURRENT_SOURCE_DIR}/../partitions.csv")
add_test(NAME flash_map_tests COMMAND flash_map_tests)

add_executable(json_tests core/json_scalar_tests.cpp
  core/json_string_tests.cpp core/json_container_tests.cpp
  core/json_duplicate_tests.cpp)
target_link_libraries(json_tests PRIVATE core GTest::gtest_main)
add_test(NAME json_tests COMMAND json_tests)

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
  ../components/boot_core/src/saved_networks.cpp
  ../components/boot_core/src/network_chooser.cpp
  ../components/boot_core/src/join_failure.cpp
  ../components/boot_core/src/joined_origin_report.cpp
  ../components/boot_core/src/announcing_credential_sink.cpp
  ../components/boot_core/src/credential_revision_cell.cpp
  ../components/boot_core/src/saved_credentials_join.cpp
  ../components/boot_core/src/reconnect_policy.cpp
  ../components/boot_core/src/roam_policy.cpp
  ../components/boot_core/src/roaming_service.cpp
  ../components/boot_core/src/wifi_status.cpp
  ../components/boot_core/src/periodic_compose.cpp
  ../components/boot_core/src/ota_activity_sink.cpp
  ../components/boot_core/src/ble_status.cpp
  ../components/boot_core/src/bt_status.cpp
  ../components/boot_core/src/shown_text.cpp
  ../components/boot_core/src/bt_health_section.cpp
  ../components/boot_core/src/health_render.cpp
  ../components/boot_core/src/power_save_name.cpp
  ../components/boot_core/src/station_power_save.cpp
  ../components/boot_core/src/health_sections.cpp
  ../components/boot_core/src/section_value.cpp
  ../components/boot_core/src/group_health_section.cpp
  ../components/boot_core/src/json_writer.cpp
  ../components/boot_core/src/ota_endpoint.cpp
  ../components/boot_core/src/recovery_endpoint.cpp
  ../components/boot_core/src/safe_slot_arbiter.cpp
  ../components/boot_core/src/health_endpoint.cpp
  ../components/boot_core/src/endpoint_response.cpp
  ../components/boot_core/src/safe_slot.cpp
  ../components/boot_core/src/safe_switch.cpp
  ../components/boot_core/src/confirm_cycle.cpp
  ../components/boot_core/src/reject_restart.cpp
  ../components/boot_core/src/analog_on_window.cpp
  ../components/boot_core/src/confirm_consent.cpp
  ../components/boot_core/src/consent_endpoint.cpp
  ../components/boot_core/src/ram_confirm_consent.cpp
  ../components/boot_core/src/confirm_progress.cpp
  ../components/boot_core/src/trial_snapshot.cpp
  ../components/boot_core/src/confirm_section.cpp
  ../components/boot_core/src/image_approval.cpp
  ../components/boot_core/src/site_consent_hook.cpp
  ../components/boot_core/src/release_version.cpp
  ../components/boot_core/src/stability_record.cpp
  ../components/boot_core/src/application.cpp
  ../components/boot_core/src/credential_presence.cpp
  ../components/boot_core/src/network_stack_status.cpp
  ../components/boot_core/src/network_start.cpp
  ../components/boot_core/src/app_server_retry.cpp
  ../components/boot_core/src/stack_retry_policy.cpp
  ../components/boot_core/src/safe_return_status.cpp
  ../components/boot_core/src/recovery_section.cpp
  ../components/boot_core/src/install_status.cpp
  ../components/boot_core/src/boot_restart_pending.cpp
  ../components/boot_core/src/brownout_tally.cpp
  ../components/boot_core/src/app_identity.cpp
  ../components/boot_core/src/board_ap_secret.cpp
  ../components/boot_core/src/no_access_path_policy.cpp
  ../components/boot_core/src/safe_copy_credentials.cpp
  ../components/boot_core/src/joined_network_record.cpp
  ../components/boot_core/src/mirror_status_cell.cpp
  ../components/boot_core/src/safe_network_mirror_job.cpp
  ../components/boot_core/src/safe_copy_section.cpp
  ../components/boot_core/src/rollback_note.cpp
  ../components/boot_core/src/marking_credential_sink.cpp)
target_include_directories(boot_core PUBLIC ../components/boot_core/include)
target_link_libraries(boot_core PUBLIC core)

add_executable(safe_image_scanner_tests boot_core/safe_image_scanner_tests.cpp)
target_link_libraries(safe_image_scanner_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME safe_image_scanner_tests COMMAND safe_image_scanner_tests)

add_executable(boot_constants_tests boot_core/boot_constants_tests.cpp)
target_link_libraries(boot_constants_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME boot_constants_tests COMMAND boot_constants_tests)

add_executable(no_access_path_policy_tests
  boot_core/no_access_path_policy_tests.cpp)
target_link_libraries(no_access_path_policy_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME no_access_path_policy_tests
  COMMAND no_access_path_policy_tests)

add_executable(board_ap_secret_tests
  boot_core/board_ap_secret_tests.cpp)
target_link_libraries(board_ap_secret_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME board_ap_secret_tests COMMAND board_ap_secret_tests)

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
add_executable(release_window_tests boot_core/release_window_tests.cpp)
target_link_libraries(release_window_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME release_window_tests COMMAND release_window_tests)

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

add_executable(saved_networks_tests boot_core/saved_networks_tests.cpp)
target_link_libraries(saved_networks_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME saved_networks_tests COMMAND saved_networks_tests)

add_executable(network_chooser_tests boot_core/network_chooser_tests.cpp)
target_link_libraries(network_chooser_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME network_chooser_tests COMMAND network_chooser_tests)

add_executable(join_failure_tests boot_core/join_failure_tests.cpp)
target_link_libraries(join_failure_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME join_failure_tests COMMAND join_failure_tests)

add_executable(wifi_status_tests boot_core/wifi_status_tests.cpp)
target_link_libraries(wifi_status_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME wifi_status_tests COMMAND wifi_status_tests)

add_executable(reconnect_policy_tests boot_core/reconnect_policy_tests.cpp)
target_link_libraries(reconnect_policy_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME reconnect_policy_tests COMMAND reconnect_policy_tests)

add_executable(render_health_tests boot_core/render_health_tests.cpp)
target_include_directories(render_health_tests PRIVATE boot_core)
target_link_libraries(render_health_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME render_health_tests COMMAND render_health_tests)

add_executable(render_power_save_tests boot_core/render_power_save_tests.cpp)
target_include_directories(render_power_save_tests PRIVATE boot_core)
target_link_libraries(render_power_save_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME render_power_save_tests COMMAND render_power_save_tests)

add_executable(station_power_save_tests
  boot_core/station_power_save_tests.cpp)
target_link_libraries(station_power_save_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME station_power_save_tests COMMAND station_power_save_tests)

add_executable(section_types_tests boot_core/section_types_tests.cpp)
target_link_libraries(section_types_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME section_types_tests COMMAND section_types_tests)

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

add_executable(confirm_ble_closed_tests boot_core/confirm_ble_closed_tests.cpp)
target_link_libraries(confirm_ble_closed_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME confirm_ble_closed_tests COMMAND confirm_ble_closed_tests)

add_executable(confirm_valid_image_tests
  boot_core/confirm_valid_image_tests.cpp)
target_link_libraries(confirm_valid_image_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME confirm_valid_image_tests COMMAND confirm_valid_image_tests)

add_executable(confirm_reject_restart_tests
  boot_core/confirm_reject_restart_tests.cpp)
target_link_libraries(confirm_reject_restart_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME confirm_reject_restart_tests
  COMMAND confirm_reject_restart_tests)

add_executable(application_tests boot_core/application_tests.cpp)
target_link_libraries(application_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME application_tests COMMAND application_tests)

add_executable(application_stability_tests
  boot_core/application_stability_tests.cpp)
target_link_libraries(application_stability_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME application_stability_tests
  COMMAND application_stability_tests)

add_executable(application_recovery_tests
  boot_core/application_recovery_tests.cpp)
target_link_libraries(application_recovery_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME application_recovery_tests COMMAND application_recovery_tests)

add_executable(application_minimal_mode_tests
  boot_core/application_minimal_mode_tests.cpp)
target_link_libraries(application_minimal_mode_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME application_minimal_mode_tests
  COMMAND application_minimal_mode_tests)

add_library(boot_shell_logic
  ../components/boot_shell/src/ota_subtypes.cpp
  ../components/boot_shell/src/idf_boot_state_query.cpp
  ../components/boot_shell/src/reset_cause.cpp
  ../components/boot_shell/src/idf_slot_table.cpp
  ../components/boot_shell/src/idf_ota_sink.cpp
  ../components/boot_shell/src/idf_boot_control.cpp
  ../components/boot_shell/src/nvs_reset_history.cpp
  ../components/boot_shell/src/nvs_reject_restart_note.cpp
  ../components/boot_shell/src/nvs_safe_switch_note.cpp
  ../components/boot_shell/src/nvs_rollback_seen.cpp
  ../components/boot_shell/src/idf_boot_button.cpp
  ../components/boot_shell/src/nvs_read_only_session.cpp
  ../components/boot_shell/src/safe_wifi_credentials.cpp
  ../components/boot_shell/src/nvs_safe_network_mirror.cpp
  ../components/boot_shell/src/passphrase_failure.cpp
  ../components/boot_shell/src/nvs_blob_store.cpp
  ../components/boot_shell/src/nvs_wifi_prod_store.cpp
  ../components/boot_shell/src/nvs_production_newer_mark.cpp
  ../components/boot_shell/src/wifi_station.cpp
  ../components/boot_shell/src/gated_wifi_api.cpp
  ../components/boot_shell/src/wifi_config_field.cpp
  ../components/boot_shell/src/esp_wifi_roaming.cpp
  ../components/boot_shell/src/roam_scanner.cpp
  ../components/boot_shell/src/saved_network_scan.cpp
  ../components/boot_shell/src/scan_watch.cpp
  ../components/boot_shell/src/scan_turn.cpp
  ../components/boot_shell/src/endpoint_route.cpp
  ../components/boot_shell/src/upload_route.cpp
  ../components/boot_shell/src/exchange_body_reader.cpp
  ../components/boot_shell/src/text_body.cpp
  ../components/boot_shell/src/deferred_exchange.cpp
  ../components/boot_shell/src/http_server.cpp
  ../components/boot_shell/src/resuming_http_api.cpp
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
  ../components/boot_shell/src/health_bridge.cpp
  ../components/boot_shell/src/network_stack.cpp
  ../components/boot_shell/src/deferred_restart.cpp
  ../components/boot_shell/src/station_mode.cpp
  ../components/boot_shell/src/nvs_board_ap_secret.cpp
  ../components/boot_shell/src/idf_linked_network.cpp)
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

add_executable(idf_slot_table_running_tests
  boot_shell/idf_slot_table_running_tests.cpp)
target_link_libraries(idf_slot_table_running_tests PRIVATE
  boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_slot_table_running_tests
  COMMAND idf_slot_table_running_tests)

add_executable(idf_slot_table_concurrency_tests
  boot_shell/idf_slot_table_concurrency_tests.cpp)
target_link_libraries(idf_slot_table_concurrency_tests PRIVATE
  boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_slot_table_concurrency_tests
  COMMAND idf_slot_table_concurrency_tests)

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

add_executable(nvs_reject_restart_note_tests
  boot_shell/nvs_reject_restart_note_tests.cpp)
target_link_libraries(nvs_reject_restart_note_tests
  PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_reject_restart_note_tests
  COMMAND nvs_reject_restart_note_tests)

add_executable(nvs_safe_switch_note_tests
  boot_shell/nvs_safe_switch_note_tests.cpp)
target_link_libraries(nvs_safe_switch_note_tests
  PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_safe_switch_note_tests
  COMMAND nvs_safe_switch_note_tests)

add_executable(safe_switch_tests boot_core/safe_switch_tests.cpp)
target_link_libraries(safe_switch_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME safe_switch_tests COMMAND safe_switch_tests)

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

add_executable(wifi_config_field_tests
  boot_shell/wifi_config_field_tests.cpp)
target_link_libraries(wifi_config_field_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME wifi_config_field_tests COMMAND wifi_config_field_tests)

add_executable(wifi_station_tests boot_shell/wifi_station_tests.cpp)
target_link_libraries(wifi_station_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME wifi_station_tests COMMAND wifi_station_tests)

add_executable(gated_wifi_api_tests boot_shell/gated_wifi_api_tests.cpp)
target_compile_definitions(gated_wifi_api_tests PRIVATE
  DIGIRADIO_MAIN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../main")
target_link_libraries(gated_wifi_api_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME gated_wifi_api_tests COMMAND gated_wifi_api_tests)

add_executable(station_mode_tests boot_shell/station_mode_tests.cpp)
target_link_libraries(station_mode_tests PRIVATE boot_shell_logic
  GTest::gtest_main)
add_test(NAME station_mode_tests COMMAND station_mode_tests)

add_executable(nvs_board_ap_secret_tests
  boot_shell/nvs_board_ap_secret_tests.cpp)
target_link_libraries(nvs_board_ap_secret_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME nvs_board_ap_secret_tests COMMAND nvs_board_ap_secret_tests)

add_executable(http_server_tests boot_shell/http_server_tests.cpp)
target_link_libraries(http_server_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME http_server_tests COMMAND http_server_tests)

add_executable(http_method_map_tests boot_shell/http_method_map_tests.cpp)
target_link_libraries(http_method_map_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME http_method_map_tests COMMAND http_method_map_tests)

add_executable(http_session_policy_tests
  boot_shell/http_session_policy_tests.cpp)
target_link_libraries(http_session_policy_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME http_session_policy_tests COMMAND http_session_policy_tests)

add_executable(chunked_reply_tests boot_shell/chunked_reply_tests.cpp)
target_link_libraries(chunked_reply_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME chunked_reply_tests COMMAND chunked_reply_tests)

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
add_executable(self_test_installer_tests
  boot_shell/self_test_installer_tests.cpp)
target_link_libraries(self_test_installer_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME self_test_installer_tests
  COMMAND self_test_installer_tests)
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

add_executable(deferred_restart_tests boot_shell/deferred_restart_tests.cpp)
target_link_libraries(deferred_restart_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME deferred_restart_tests COMMAND deferred_restart_tests)

add_library(commands ../components/commands/src/command_dispatcher.cpp)
target_include_directories(commands PUBLIC ../components/commands/include)
target_link_libraries(commands PUBLIC platform_core power_core)

add_library(ble_maint
  ../components/ble_maint/src/maintenance_password.cpp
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
  ../components/ble_maint/src/check_schedule.cpp
  ../components/ble_maint/src/session_gate.cpp
  ../components/ble_maint/src/ble_password_endpoint.cpp
  ../components/ble_maint/src/compact_status.cpp
  ../components/ble_maint/src/compact_status_endpoint.cpp
  ../components/ble_maint/src/record_health_section.cpp
  ../components/ble_maint/src/device_name.cpp
  ../components/ble_maint/src/board_password_writer.cpp
  ../components/ble_maint/src/stored_ways_in.cpp
  ../components/ble_maint/src/access_health_section.cpp
  ../components/ble_maint/src/drop_history.cpp
  ../components/ble_maint/src/link_stability.cpp
  ../components/ble_maint/src/ble_window_policy.cpp
  ../components/ble_maint/src/ble_window_cell.cpp
  ../components/ble_maint/src/sampled_ble_window.cpp)
target_include_directories(ble_maint PUBLIC ../components/ble_maint/include)
target_link_libraries(ble_maint PUBLIC commands boot_core core)

add_executable(access_health_section_tests
  ble_maint/access_health_section_tests.cpp)
target_link_libraries(access_health_section_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME access_health_section_tests
  COMMAND access_health_section_tests)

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

add_executable(board_password_tests
  ble_maint/board_password_tests.cpp)
target_include_directories(board_password_tests PRIVATE ble_maint)
target_link_libraries(board_password_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME board_password_tests COMMAND board_password_tests)

add_executable(stored_ways_in_tests
  ble_maint/stored_ways_in_tests.cpp)
target_include_directories(stored_ways_in_tests PRIVATE ble_maint)
target_link_libraries(stored_ways_in_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME stored_ways_in_tests COMMAND stored_ways_in_tests)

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
  ../components/ble_shell/src/nvs_password_store.cpp
  ../components/ble_shell/src/protocomm_link.cpp)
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

add_executable(command_inventory_tests commands/command_inventory_tests.cpp)
target_compile_definitions(command_inventory_tests PRIVATE
  DIGIRADIO_COMPONENTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../components"
  DIGIRADIO_MAIN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../main")
target_include_directories(command_inventory_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR} ../components/commands/include)
target_link_libraries(command_inventory_tests PRIVATE GTest::gtest_main)
add_test(NAME command_inventory_tests COMMAND command_inventory_tests)

add_test(NAME partitions_match_firmware
  COMMAND ${CMAKE_COMMAND} -E compare_files
          ${CMAKE_CURRENT_SOURCE_DIR}/../partitions.csv
          ${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/partitions.csv)

add_executable(ble_status_tests boot_core/ble_status_tests.cpp)
target_link_libraries(ble_status_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME ble_status_tests COMMAND ble_status_tests)

add_executable(bt_status_tests boot_core/bt_status_tests.cpp)
target_link_libraries(bt_status_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME bt_status_tests COMMAND bt_status_tests)

add_executable(shown_text_tests boot_core/shown_text_tests.cpp)
target_link_libraries(shown_text_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME shown_text_tests COMMAND shown_text_tests)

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
target_link_libraries(platform_core PUBLIC core)

add_executable(board_constants_tests platform_core/board_constants_tests.cpp)
target_link_libraries(board_constants_tests PRIVATE platform_core
  GTest::gtest_main)
target_include_directories(board_constants_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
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

# Analog power domain.
target_sources(platform_core PRIVATE
  ../components/platform_core/src/power_rails.cpp
  ../components/platform_core/src/analog_gate.cpp
  ../components/platform_core/src/gate_record.cpp
  ../components/platform_core/src/analog_pins.cpp)

add_executable(explicit_command_tests
  platform_core/explicit_command_tests.cpp)
target_link_libraries(explicit_command_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME explicit_command_tests COMMAND explicit_command_tests)

add_executable(power_rails_tests platform_core/power_rails_tests.cpp)
target_link_libraries(power_rails_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME power_rails_tests COMMAND power_rails_tests)

add_executable(analog_gate_tests platform_core/analog_gate_tests.cpp)
target_link_libraries(analog_gate_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME analog_gate_tests COMMAND analog_gate_tests)

include(../cmake/FetchRules.cmake)
uses_rules_fetch("${CMAKE_CURRENT_SOURCE_DIR}/..")
execute_process(COMMAND uses-certifier cmake-module
                OUTPUT_VARIABLE USES_CERTIFIER_MODULE
                OUTPUT_STRIP_TRAILING_WHITESPACE
                COMMAND_ERROR_IS_FATAL ANY)
include(${USES_CERTIFIER_MODULE})
uses_certifier_check(PROJECT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_library(dsp_core
  ../components/dsp_core/src/adau_boot.cpp
  ../components/dsp_core/src/mixer_inputs.cpp
  ../components/dsp_core/src/mixer_state.cpp
  ../components/dsp_core/src/mixer_rules.cpp
  ../components/dsp_core/src/mixer_names.cpp
  ../components/dsp_core/src/mixer_chip_state.cpp
  ../components/dsp_core/src/mix_scene.cpp
  ../components/dsp_core/src/factory_scenes.cpp
  ../components/dsp_core/src/headroom_rule.cpp
  ../components/dsp_core/src/routing_matrix.cpp
  ../components/dsp_core/src/scene_transition.cpp
  ../components/dsp_core/src/scene_apply.cpp
  ../components/dsp_core/src/scene_rules.cpp
  ../components/dsp_core/src/start_admission.cpp
  ../components/dsp_core/src/eq_curve.cpp
  ../components/dsp_core/src/curve_boost.cpp
  ../components/dsp_core/src/eq_designer.cpp
  ../components/dsp_core/src/eq_preset.cpp
  ../components/dsp_core/src/factory_presets.cpp
  ../components/dsp_core/src/preset_book.cpp
  ../components/dsp_core/src/record_frame.cpp
  ../components/dsp_core/src/active_sound_record.cpp
  ../components/dsp_core/src/custom_scene.cpp
  ../components/dsp_core/src/preset_record.cpp
  ../components/dsp_core/src/scene_record.cpp
  ../components/dsp_core/src/cell_pair.cpp
  ../components/dsp_core/src/gain_glide.cpp
  ../components/dsp_core/src/input_strip_writer.cpp
  ../components/dsp_core/src/output_strip_writer.cpp
  ../components/dsp_core/src/bypass_controls.cpp
  ../components/dsp_core/src/after_download.cpp
  ../components/dsp_core/src/scene_step_player.cpp
  ../components/dsp_core/src/scene_lowering.cpp
  ../components/dsp_core/src/scene_undo.cpp
  ../components/dsp_core/src/scene_playback.cpp
  ../components/dsp_core/src/speaker_correction_writer.cpp
  ../components/dsp_core/src/scene_desk.cpp
  ../components/dsp_core/src/source_crossfade.cpp
  ../components/dsp_core/src/eq_bank_switch.cpp
  ../components/dsp_core/src/stage_load.cpp
  ../components/dsp_core/src/output_record.cpp
  ../components/dsp_core/src/toslink_enable_register.cpp
  ../components/dsp_core/src/toslink_pin_register.cpp
  ../components/dsp_core/src/toslink_power.cpp
  ../components/dsp_core/src/compressor.cpp
  ../components/dsp_core/src/compressor_setup.cpp
  ../components/dsp_core/src/toslink_delay_control.cpp
  ../components/dsp_core/src/test_signal_control.cpp
  ../components/dsp_core/src/sound_values.cpp
  ../components/dsp_core/src/beep_route.cpp
  ../components/dsp_core/src/listening_desk.cpp
  ../components/dsp_core/src/strip_start_setup.cpp
  ../components/dsp_core/src/ramped_speaker_level.cpp
  ../components/dsp_core/src/chip_toslink_conditions.cpp
  ../components/dsp_core/src/ducking.cpp
  ../components/dsp_core/src/word_mix.cpp
  ../components/dsp_core/src/table_write.cpp
  ../components/dsp_core/src/stereo_image.cpp
  ../components/dsp_core/src/silent_section.cpp
  ../components/dsp_core/src/enhancements_read.cpp
  ../components/dsp_core/src/enhance_level.cpp
  ../components/dsp_core/src/level_meter.cpp
  ../components/dsp_core/src/meter_id.cpp
  ../components/dsp_core/src/meter_level.cpp
  ../components/dsp_core/src/meter_sweeper.cpp
  ../components/dsp_core/src/bass_boost.cpp
  ../components/dsp_core/src/adau_registers.cpp
  ../components/dsp_core/src/audio_controls.cpp
  ../components/dsp_core/src/audio_mailbox.cpp
  ../components/dsp_core/src/audio_settings.cpp
  ../components/dsp_core/src/audio_snapshot.cpp
  ../components/dsp_core/src/cell_override.cpp
  ../components/dsp_core/src/cell_read.cpp
  ../components/dsp_core/src/muted_maintenance.cpp
  ../components/dsp_core/src/command_clock.cpp
  ../components/dsp_core/src/u14_gate.cpp
  ../components/dsp_core/src/u14_writer_session.cpp
  ../components/dsp_core/src/u14_service.cpp
  ../components/dsp_core/src/u14_classify.cpp
  ../components/dsp_core/src/u14_read_job.cpp
  ../components/dsp_core/src/cell_spi_link.cpp
  ../components/dsp_core/src/core_probe.cpp
  ../components/dsp_core/src/core_watch.cpp
  ../components/dsp_core/src/dsp_service.cpp
  ../components/dsp_core/src/dsp_task_tick.cpp
  ../components/dsp_core/src/sound_gate.cpp
  ../components/dsp_core/src/sound_hold.cpp
  ../components/dsp_core/src/eeprom_25aa1024.cpp
  ../components/dsp_core/src/big_endian.cpp
  ../components/dsp_core/src/sigma_server.cpp
  ../components/dsp_core/src/sigma_connection_loop.cpp
  ../components/dsp_core/src/bridge_tick.cpp
  ../components/dsp_core/src/bridge_session.cpp
  ../components/dsp_core/src/bridge_exchange.cpp
  ../components/dsp_core/src/bridge_controller.cpp
  ../components/dsp_core/src/biquad.cpp
  ../components/dsp_core/src/biquad_coeffs.cpp
  ../components/dsp_core/src/imported_biquad.cpp
  ../components/dsp_core/src/speaker_correction.cpp
  ../components/dsp_core/src/eq_settings.cpp
  ../components/dsp_core/src/eq_words.cpp
  ../components/dsp_core/src/feature_applier.cpp
  ../components/dsp_core/src/fixed_point.cpp
  ../components/dsp_core/src/gated_adau_bus.cpp
  ../components/dsp_core/src/gated_dsp_pins.cpp
  ../components/dsp_core/src/gpio_dsp_pins.cpp
  ../components/dsp_core/src/healthy_read.cpp
  ../components/dsp_core/src/i2s_option.cpp
  ../components/dsp_core/src/output_mute.cpp
  ../components/dsp_core/src/path_controls.cpp
  ../components/dsp_core/src/net_address.cpp
  ../components/dsp_core/src/platform_errors.cpp
  ../components/dsp_core/src/sound_controls.cpp
  ../components/dsp_core/src/sound_restoring_setup.cpp
  ../components/dsp_core/src/program_image.cpp
  ../components/dsp_core/src/program_loader.cpp
  ../components/dsp_core/src/rails_analog_power.cpp
  ../components/dsp_core/src/register_span.cpp
  ../components/dsp_core/src/safeload.cpp
  ../components/dsp_core/src/safeload_writer.cpp
  ../components/dsp_core/src/selfboot_image.cpp
  ../components/dsp_core/src/snapshot_run_state.cpp
  ../components/dsp_core/src/sigma_blocks.cpp
  ../components/dsp_core/src/sigma_bridge_core.cpp
  ../components/dsp_core/src/sigma_parser.cpp
  ../components/dsp_core/src/sigma_policy.cpp
  ../components/dsp_core/src/sigma_protocol.cpp
  ../components/dsp_core/src/spi_adau_bus.cpp
  ../components/dsp_core/src/spi_frame.cpp
  ../components/dsp_core/src/volume_ramp.cpp
  ../components/dsp_core/src/volume_readback.cpp
  ../components/dsp_core/src/zone_fit.cpp)
target_include_directories(dsp_core PUBLIC ../components/dsp_core/include)
target_link_libraries(dsp_core PUBLIC core platform_core boot_core)

add_executable(dsp_core_tests
  dsp_core/adau_spi_device_tests.cpp
  dsp_core/adau_boot_tests.cpp
  dsp_core/record_frame_tests.cpp
  dsp_core/scene_record_tests.cpp
  dsp_core/preset_record_tests.cpp
  dsp_core/active_sound_record_tests.cpp
  dsp_core/mixer_state_tests.cpp
  dsp_core/mixer_rules_tests.cpp
  dsp_core/mixer_chip_state_tests.cpp
  dsp_core/mix_strips_tests.cpp
  dsp_core/mix_scene_tests.cpp
  dsp_core/headroom_rule_tests.cpp
  dsp_core/routing_matrix_tests.cpp
  dsp_core/input_strip_writer_tests.cpp
  dsp_core/output_strip_writer_tests.cpp
  dsp_core/bypass_controls_tests.cpp
  dsp_core/after_download_tests.cpp
  dsp_core/scene_step_player_tests.cpp
  dsp_core/scene_playback_tests.cpp
  dsp_core/speaker_correction_writer_tests.cpp
  dsp_core/scene_desk_tests.cpp
  dsp_core/sound_restore_tests.cpp
  dsp_core/source_crossfade_tests.cpp
  dsp_core/beep_route_tests.cpp
  dsp_core/strip_start_tests.cpp
  dsp_core/v6_start_tests.cpp
  dsp_core/listening_desk_tests.cpp
  dsp_core/eq_bank_switch_tests.cpp
  dsp_core/toslink_enable_register_tests.cpp
  dsp_core/toslink_pin_register_tests.cpp
  dsp_core/toslink_power_tests.cpp
  dsp_core/scene_input_tests.cpp
  dsp_core/scene_output_tests.cpp
  dsp_core/scene_optical_tests.cpp
  dsp_core/scene_rules_tests.cpp
  dsp_core/start_admission_tests.cpp
  dsp_core/scene_replay_tests.cpp
  dsp_core/eq_curve_tests.cpp
  dsp_core/curve_boost_tests.cpp
  dsp_core/eq_designer_tests.cpp
  dsp_core/biquad_coeffs_tests.cpp
  dsp_core/imported_biquad_tests.cpp
  dsp_core/speaker_correction_tests.cpp
  dsp_core/factory_presets_tests.cpp
  dsp_core/preset_book_tests.cpp
  dsp_core/adau_registers_tests.cpp
  dsp_core/dsp_service_start_tests.cpp
  dsp_core/audio_controls_tests.cpp
  dsp_core/audio_mailbox_tests.cpp
  dsp_core/command_clock_tests.cpp
  dsp_core/bridge_exchange_tests.cpp
  dsp_core/bridge_session_tests.cpp
  dsp_core/bridge_tick_tests.cpp
  dsp_core/sigma_server_tests.cpp
  dsp_core/core_watch_tests.cpp
  dsp_core/dsp_constants_tests.cpp
  dsp_core/dsp_service_tests.cpp
  dsp_core/dsp_maintenance_tests.cpp
  dsp_core/dsp_task_tick_meter_tests.cpp
  dsp_core/dsp_task_tick_sound_tests.cpp
  dsp_core/dsp_task_tick_timing_tests.cpp
  dsp_core/dsp_task_tick_tests.cpp
  dsp_core/optical_return_tests.cpp
  dsp_core/sound_gate_strip_tests.cpp
  dsp_core/sound_gate_tests.cpp
  dsp_core/u14_read_tests.cpp
  dsp_core/u14_service_tests.cpp
  dsp_core/cell_spi_link_tests.cpp
  dsp_core/level_meter_tests.cpp
  dsp_core/meter_id_tests.cpp
  dsp_core/meter_level_tests.cpp
  dsp_core/meter_sweeper_tests.cpp
  dsp_core/eeprom_25aa1024_tests.cpp
  dsp_core/eq_design_tests.cpp
  dsp_core/feature_applier_tests.cpp
  dsp_core/fixed_point_tests.cpp
  dsp_core/gated_ports_tests.cpp
  dsp_core/healthy_read_tests.cpp
  dsp_core/i2s_option_tests.cpp
  dsp_core/net_address_tests.cpp
  dsp_core/platform_adapters_tests.cpp
  dsp_core/enhancement_command_tests.cpp
  dsp_core/path_command_tests.cpp
  dsp_core/compressor_command_tests.cpp
  dsp_core/compressor_startup_tests.cpp
  dsp_core/sound_command_tests.cpp
  dsp_core/source_sound_tests.cpp
  dsp_core/startup_order_tests.cpp
  dsp_core/program_image_tests.cpp
  dsp_core/program_v6_image_tests.cpp
  dsp_core/program_v6_map_tests.cpp
  dsp_core/program_loader_tests.cpp
  dsp_core/safeload_tests.cpp
  dsp_core/safeload_writer_tests.cpp
  dsp_core/selfboot_image_tests.cpp
  dsp_core/snapshot_run_state_tests.cpp
  dsp_core/sigma_blocks_tests.cpp
  dsp_core/sigma_bridge_tests.cpp
  dsp_core/sigma_v5_tests.cpp
  dsp_core/sigma_parser_tests.cpp
  dsp_core/spi_frame_tests.cpp)
target_include_directories(dsp_core_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(dsp_core_tests PRIVATE dsp_core platform_core
  GTest::gtest_main)
add_test(NAME dsp_core_tests COMMAND dsp_core_tests)

# The committed DSP program image: the tests read it and check its digest,
# and it must be what the converter makes from the committed export.
set(DSP_PROGRAM_V5
  ${CMAKE_CURRENT_SOURCE_DIR}/../components/dsp_core/data/dsp_program_v5.bin)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${DSP_PROGRAM_V5})
file(SHA256 ${DSP_PROGRAM_V5} DSP_PROGRAM_V5_SHA256)
target_compile_definitions(dsp_core_tests PRIVATE
  DSP_PROGRAM_V5_PATH="${DSP_PROGRAM_V5}"
  DSP_PROGRAM_V5_SHA256="${DSP_PROGRAM_V5_SHA256}")

# The data of the U14 operation, checked the same way.
foreach(U14_DATA SELFBOOT_V5:selfboot_v5 EEPROM_WRITER:eeprom_writer)
  string(REPLACE ":" ";" U14_DATA ${U14_DATA})
  list(GET U14_DATA 0 U14_NAME)
  list(GET U14_DATA 1 U14_FILE)
  set(U14_PATH
    ${CMAKE_CURRENT_SOURCE_DIR}/../components/dsp_core/data/${U14_FILE}.bin)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${U14_PATH})
  file(SHA256 ${U14_PATH} U14_SHA256)
  target_compile_definitions(dsp_core_tests PRIVATE
    ${U14_NAME}_PATH="${U14_PATH}" ${U14_NAME}_SHA256="${U14_SHA256}")
endforeach()

target_compile_definitions(dsp_core_tests PRIVATE
  EEPROM_WRITER_PARAM_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/dsp/sigmastudio/eeprom_writer/export/DigiRadio_EepromWriter_ADAU145xSchematic_0_PARAM.h")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(DSP_IMAGE_TOOLS ${CMAKE_CURRENT_SOURCE_DIR}/../tools/dsp_image)
# The self boot image of U14 still holds program v5: its test compares it with
# the image made from the export of v5, not with the downloaded program.
set(DSP_SELFBOOT_PROGRAM ${CMAKE_CURRENT_BINARY_DIR}/selfboot_program_v5.bin)
add_custom_command(OUTPUT ${DSP_SELFBOOT_PROGRAM}
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/make_dsp_image.py
          --export ${CMAKE_CURRENT_SOURCE_DIR}/../../dsp/export
          --stem DigiRadio_ADAU1452_v5_ADAU145xSchematic_0
          --output ${DSP_SELFBOOT_PROGRAM}
  VERBATIM)
add_custom_target(dsp_selfboot_program DEPENDS ${DSP_SELFBOOT_PROGRAM})
add_dependencies(dsp_core_tests dsp_selfboot_program)
target_compile_definitions(dsp_core_tests PRIVATE
  SELFBOOT_PROGRAM_PATH="${DSP_SELFBOOT_PROGRAM}")
add_test(NAME dsp_image_converter_tests
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/test_make_dsp_image.py)
add_test(NAME dsp_image_generate
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/make_dsp_image.py
          --output ${CMAKE_CURRENT_BINARY_DIR}/dsp_program_v5.bin)
set_tests_properties(dsp_image_generate PROPERTIES FIXTURES_SETUP dsp_image)
add_test(NAME dsp_image_reproducible
  COMMAND ${CMAKE_COMMAND} -E compare_files
          ${CMAKE_CURRENT_BINARY_DIR}/dsp_program_v5.bin ${DSP_PROGRAM_V5})
set_tests_properties(dsp_image_reproducible PROPERTIES
  FIXTURES_REQUIRED dsp_image)

# Program v6 is built beside v5.1: the tests read its image and its export,
# and it must be what the converter makes from that export. The firmware does
# not embed it yet.
set(DSP_PROGRAM_V6
  ${CMAKE_CURRENT_SOURCE_DIR}/../components/dsp_core/data/dsp_program_v6.bin)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  ${DSP_PROGRAM_V6})
file(SHA256 ${DSP_PROGRAM_V6} DSP_PROGRAM_V6_SHA256)
string(CONCAT DSP_V6_EXPORT_STEM
  ${CMAKE_CURRENT_SOURCE_DIR}/../../dsp/v6/export/
  DigiRadio_ADAU1452_v6_ADAU145xSchematic_0)
target_compile_definitions(dsp_core_tests PRIVATE
  DSP_PROGRAM_V6_PATH="${DSP_PROGRAM_V6}"
  DSP_PROGRAM_V6_SHA256="${DSP_PROGRAM_V6_SHA256}"
  DSP_V6_EXPORT_STEM="${DSP_V6_EXPORT_STEM}")
add_test(NAME dsp_program_v6_tool_tests
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/test_program_v6.py)
add_test(NAME dsp_image_v6_generate
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/make_dsp_image.py
          --program v6
          --output ${CMAKE_CURRENT_BINARY_DIR}/dsp_program_v6.bin)
set_tests_properties(dsp_image_v6_generate PROPERTIES
  FIXTURES_SETUP dsp_image_v6)
add_test(NAME dsp_image_v6_reproducible
  COMMAND ${CMAKE_COMMAND} -E compare_files
          ${CMAKE_CURRENT_BINARY_DIR}/dsp_program_v6.bin ${DSP_PROGRAM_V6})
set_tests_properties(dsp_image_v6_reproducible PROPERTIES
  FIXTURES_REQUIRED dsp_image_v6)

# The EEPROM writer program must be what the converter makes from the export
# of its own SigmaStudio+ project; the self boot image is the one that project
# folder of the DSP holds.
set(DSP_DATA ${CMAKE_CURRENT_SOURCE_DIR}/../components/dsp_core/data)
set(DSP_WRITER_EXPORT
  ${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/dsp/sigmastudio/eeprom_writer/export)
add_test(NAME dsp_writer_generate
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/make_dsp_image.py
          --export ${DSP_WRITER_EXPORT}
          --stem DigiRadio_EepromWriter_ADAU145xSchematic_0
          --output ${CMAKE_CURRENT_BINARY_DIR}/eeprom_writer.bin)
set_tests_properties(dsp_writer_generate PROPERTIES FIXTURES_SETUP dsp_writer)
add_test(NAME dsp_writer_reproducible
  COMMAND ${CMAKE_COMMAND} -E compare_files
          ${CMAKE_CURRENT_BINARY_DIR}/eeprom_writer.bin
          ${DSP_DATA}/eeprom_writer.bin)
set_tests_properties(dsp_writer_reproducible PROPERTIES
  FIXTURES_REQUIRED dsp_writer)
add_test(NAME dsp_selfboot_image_is_current
  COMMAND ${CMAKE_COMMAND} -E compare_files
          ${DSP_DATA}/selfboot_v5.bin
          ${CMAKE_CURRENT_SOURCE_DIR}/../../dsp/selfboot/adau1452_selfboot_v5.bin)

# The converter of the cell maps, over synthetic exports.
add_test(NAME dsp_cell_map_converter_tests
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/test_make_cell_map.py)
add_test(NAME dsp_group_map_tests
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/test_group_maps.py)

# The stack budget check (K5), over a synthetic disassembly. The check of
# the release ELF itself runs in the firmware-image job of the workflow.
add_test(NAME stack_budget_tests
  COMMAND ${Python3_EXECUTABLE} -I
          ${CMAKE_CURRENT_SOURCE_DIR}/../tools/stack_budget/test_stack_budget.py)

# And the headers of program v6, main map and groups.
set(DSP_V6_MAPS ${CMAKE_CURRENT_BINARY_DIR}/v6_maps)
file(MAKE_DIRECTORY ${DSP_V6_MAPS})
add_test(NAME dsp_cell_map_v6_reproducible
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/make_cell_map.py
          --program v6
          --output ${DSP_V6_MAPS}/cell_map_v6_constants.hpp
          --compare
          ${CMAKE_CURRENT_SOURCE_DIR}/../components/dsp_core/include/dsp/cell_map_v6_constants.hpp
          --groups ${DSP_V6_MAPS}
          --compare-groups
          ${CMAKE_CURRENT_SOURCE_DIR}/../components/dsp_core/include/dsp)

# Sound of program v5 as downloaded: the committed header is what the export
# gives, and the generator refuses another program.
set(DSP_EQ_DEFAULT
  ${CMAKE_CURRENT_SOURCE_DIR}/../components/dsp_core/include/dsp/eq_default_v5_constants.hpp)
add_test(NAME dsp_eq_default_tests
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/test_make_eq_default.py)
add_test(NAME dsp_eq_default_reproducible
  COMMAND ${Python3_EXECUTABLE} -I ${DSP_IMAGE_TOOLS}/make_eq_default.py
          --output ${CMAKE_CURRENT_BINARY_DIR}/eq_default_v5_constants.hpp
          --compare ${DSP_EQ_DEFAULT})
# Pin probe.
target_sources(platform_core PRIVATE
  ../components/platform_core/src/probe_request.cpp
  ../components/platform_core/src/pin_probe.cpp)

add_executable(probe_request_tests platform_core/probe_request_tests.cpp)
target_link_libraries(probe_request_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME probe_request_tests COMMAND probe_request_tests)

add_executable(pin_probe_tests platform_core/pin_probe_tests.cpp)
target_link_libraries(pin_probe_tests PRIVATE platform_core GTest::gtest_main)
add_test(NAME pin_probe_tests COMMAND pin_probe_tests)

add_executable(probe_http_tests platform_core/probe_http_tests.cpp)
target_link_libraries(probe_http_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME probe_http_tests COMMAND probe_http_tests)

# Power management.
add_library(power_core
  ../components/power_core/src/charge_limit.cpp
  ../components/power_core/src/bq25896.cpp
  ../components/power_core/src/bq25896_adc.cpp
  ../components/power_core/src/bq25896_io.cpp
  ../components/power_core/src/charge_keeper.cpp
  ../components/power_core/src/identified_battery_fitment.cpp
  ../components/power_core/src/charger_status.cpp
  ../components/power_core/src/charger_measurements.cpp
  ../components/power_core/src/fault_hold.cpp
  ../components/power_core/src/max17048.cpp
  ../components/power_core/src/max17048_register_io.cpp
  ../components/power_core/src/power_alert.cpp
  ../components/power_core/src/power_monitor.cpp
  ../components/power_core/src/power_status_cell.cpp
  ../components/power_core/src/power_health.cpp
  ../components/power_core/src/ota_power_guard.cpp
  ../components/power_core/src/power_boot.cpp
  ../components/power_core/src/analog_control.cpp
  ../components/power_core/src/analog_auto_policy.cpp
  ../components/power_core/src/idle_off.cpp
  ../components/power_core/src/low_battery_tracker.cpp
  ../components/power_core/src/charger_upkeep.cpp
  ../components/power_core/src/charge_temperature.cpp
  ../components/power_core/src/charge_level.cpp
  ../components/power_core/src/full_mark.cpp
  ../components/power_core/src/gauge_keeper.cpp
  ../components/power_core/src/battery_runtime.cpp
  ../components/power_core/src/electrical_history.cpp
  ../components/power_core/src/history_cell.cpp
  ../components/power_core/src/history_sampler.cpp
  ../components/power_core/src/status_fanout.cpp
  ../components/power_core/src/drain_estimate.cpp
  ../components/power_core/src/board_loads.cpp)
target_include_directories(power_core PUBLIC
  ../components/power_core/include)
target_link_libraries(power_core PUBLIC platform_core boot_core)

add_executable(bq25896_registers_tests
  power_core/bq25896_registers_tests.cpp)
target_link_libraries(bq25896_registers_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME bq25896_registers_tests COMMAND bq25896_registers_tests)

add_executable(charge_limit_tests power_core/charge_limit_tests.cpp)
target_link_libraries(charge_limit_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME charge_limit_tests COMMAND charge_limit_tests)

add_executable(bq25896_tests power_core/bq25896_tests.cpp)
target_include_directories(bq25896_tests PRIVATE platform_core)
target_link_libraries(bq25896_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME bq25896_tests COMMAND bq25896_tests)

add_executable(bq25896_measure_tests power_core/bq25896_measure_tests.cpp)
target_include_directories(bq25896_measure_tests PRIVATE platform_core)
target_link_libraries(bq25896_measure_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME bq25896_measure_tests COMMAND bq25896_measure_tests)

add_executable(charge_keeper_tests power_core/charge_keeper_tests.cpp)
target_include_directories(charge_keeper_tests PRIVATE platform_core)
target_link_libraries(charge_keeper_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME charge_keeper_tests COMMAND charge_keeper_tests)

add_executable(fault_hold_tests power_core/fault_hold_tests.cpp)
target_include_directories(fault_hold_tests PRIVATE platform_core)
target_link_libraries(fault_hold_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME fault_hold_tests COMMAND fault_hold_tests)

add_executable(charge_temperature_tests
  power_core/charge_temperature_tests.cpp)
target_link_libraries(charge_temperature_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME charge_temperature_tests COMMAND charge_temperature_tests)

add_executable(charger_status_tests power_core/charger_status_tests.cpp)
target_include_directories(charger_status_tests PRIVATE platform_core)
target_link_libraries(charger_status_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME charger_status_tests COMMAND charger_status_tests)

add_executable(max17048_tests power_core/max17048_tests.cpp)
target_include_directories(max17048_tests PRIVATE platform_core)
target_link_libraries(max17048_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME max17048_tests COMMAND max17048_tests)

add_executable(power_alert_tests power_core/power_alert_tests.cpp)
target_include_directories(power_alert_tests PRIVATE platform_core)
target_link_libraries(power_alert_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME power_alert_tests COMMAND power_alert_tests)

add_executable(power_monitor_tests power_core/power_monitor_tests.cpp
  power_core/power_monitor_reading_tests.cpp)
target_include_directories(power_monitor_tests PRIVATE platform_core)
target_link_libraries(power_monitor_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME power_monitor_tests COMMAND power_monitor_tests)

add_executable(electrical_history_tests
  power_core/electrical_history_tests.cpp)
target_include_directories(electrical_history_tests PRIVATE platform_core power_core)
target_link_libraries(electrical_history_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME electrical_history_tests COMMAND electrical_history_tests)

add_executable(history_sampler_tests
  power_core/history_sampler_tests.cpp)
target_include_directories(history_sampler_tests PRIVATE platform_core power_core .)
target_link_libraries(history_sampler_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME history_sampler_tests COMMAND history_sampler_tests)

add_executable(drain_estimate_tests
  power_core/drain_estimate_tests.cpp)
target_include_directories(drain_estimate_tests PRIVATE platform_core power_core .)
target_link_libraries(drain_estimate_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME drain_estimate_tests COMMAND drain_estimate_tests)

add_executable(board_loads_tests
  power_core/board_loads_tests.cpp)
target_include_directories(board_loads_tests PRIVATE platform_core power_core .)
target_link_libraries(board_loads_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME board_loads_tests COMMAND board_loads_tests)

add_executable(input_limit_tests power_core/input_limit_tests.cpp)
target_include_directories(input_limit_tests PRIVATE platform_core)
target_link_libraries(input_limit_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME input_limit_tests COMMAND input_limit_tests)

add_executable(power_status_cell_tests power_core/power_status_cell_tests.cpp)
target_link_libraries(power_status_cell_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME power_status_cell_tests COMMAND power_status_cell_tests)

add_executable(power_health_tests power_core/power_health_tests.cpp)
target_include_directories(power_health_tests PRIVATE platform_core net_api)
target_link_libraries(power_health_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME power_health_tests COMMAND power_health_tests)

add_executable(ota_power_guard_tests power_core/ota_power_guard_tests.cpp)
target_include_directories(ota_power_guard_tests PRIVATE platform_core)
target_link_libraries(ota_power_guard_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME ota_power_guard_tests COMMAND ota_power_guard_tests)

add_executable(fault_set_tests power_core/fault_set_tests.cpp)
target_link_libraries(fault_set_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME fault_set_tests COMMAND fault_set_tests)

add_executable(power_boot_tests power_core/power_boot_tests.cpp)
target_include_directories(power_boot_tests PRIVATE platform_core)
target_link_libraries(power_boot_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME power_boot_tests COMMAND power_boot_tests)

# ESP-IDF adapters of the board interfaces: only the part without ESP-IDF.
add_library(platform_shell_host
  ../components/platform_shell/src/error_mapping.cpp)
target_include_directories(platform_shell_host PUBLIC
  ../components/platform_shell/include
  ../components/platform_core/include
  ../components/core/include)

add_executable(error_mapping_tests
  platform_shell/error_mapping_tests.cpp)
target_link_libraries(error_mapping_tests PRIVATE platform_shell_host
  GTest::gtest_main)
add_test(NAME error_mapping_tests COMMAND error_mapping_tests)

add_library(storage_shell_host
  ../components/storage_shell/src/delay_ticks.cpp)
target_include_directories(storage_shell_host PUBLIC
  ../components/storage_shell/include)
target_include_directories(storage_shell_host PUBLIC
  ../components/core/include)

add_executable(delay_ticks_tests storage_shell/delay_ticks_tests.cpp)
target_link_libraries(delay_ticks_tests PRIVATE storage_shell_host
  GTest::gtest_main)
add_test(NAME delay_ticks_tests COMMAND delay_ticks_tests)

add_library(storage_shell_bit_bang
  ../components/storage_shell/src/bit_bang_flash_io.cpp
  ../components/storage_shell/src/u3_block_ops.cpp
  ../components/storage_shell/src/bit_bang_flash_attach.cpp)
target_include_directories(storage_shell_bit_bang PUBLIC
  ../components/storage_shell/include)
target_link_libraries(storage_shell_bit_bang PUBLIC storage_core)

add_executable(bit_bang_flash_io_tests
  storage_shell/bit_bang_flash_io_tests.cpp)
target_link_libraries(bit_bang_flash_io_tests PRIVATE storage_shell_bit_bang
  GTest::gtest_main)
add_test(NAME bit_bang_flash_io_tests COMMAND bit_bang_flash_io_tests)

add_executable(u3_block_ops_tests storage_shell/u3_block_ops_tests.cpp)
target_link_libraries(u3_block_ops_tests PRIVATE storage_shell_bit_bang
  GTest::gtest_main)
add_test(NAME u3_block_ops_tests COMMAND u3_block_ops_tests)

add_library(bt1058
  ../components/bt1058/src/bt_at_line.cpp
  ../components/bt1058/src/bt_device_name.cpp
  ../components/bt1058/src/bt_event.cpp
  ../components/bt1058/src/bt_line_assembler.cpp
  ../components/bt1058/src/bt_power_sequencer.cpp
  ../components/bt1058/src/bt_settings_reconciler.cpp)
target_include_directories(bt1058 PUBLIC ../components/bt1058/include)

add_executable(bt_at_line_tests bt1058/bt_at_line_tests.cpp)
target_link_libraries(bt_at_line_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_at_line_tests COMMAND bt_at_line_tests)

add_library(radio_core
  ../components/radio_core/src/msc_group.cpp
  ../components/radio_core/src/mot_header.cpp
  ../components/radio_core/src/slot_book.cpp
  ../components/radio_core/src/slide_shelf.cpp
  ../components/radio_core/src/mot_object.cpp
  ../components/radio_core/src/slide_signature.cpp
  ../components/radio_core/src/slide_assembler.cpp
  ../components/radio_core/src/slide_presenter.cpp
  ../components/radio_core/src/slide_collector.cpp
  ../components/radio_core/src/metadata_box.cpp
  ../components/radio_core/src/programme_data.cpp
  ../components/radio_core/src/service_data_job.cpp
  ../components/radio_core/src/radio_activities.cpp
  ../components/radio_core/src/dls.cpp
  ../components/radio_core/src/item_tags.cpp
  ../components/radio_core/src/dynamic_label_state.cpp
  ../components/radio_core/src/service_data.cpp
  ../components/radio_core/src/service_data_reader.cpp
  ../components/radio_core/src/utf8_char.cpp
  ../components/radio_core/src/dab_text.cpp
  ../components/radio_core/src/si_command.cpp
  ../components/radio_core/src/xtal_record.cpp
  ../components/radio_core/src/crystal_resolver.cpp
  ../components/radio_core/src/crystal_settings.cpp
  ../components/radio_core/src/crystal_math.cpp
  ../components/radio_core/src/si_reply.cpp
  ../components/radio_core/src/dab_channel.cpp
  ../components/radio_core/src/command_bytes.cpp
  ../components/radio_core/src/dab_command.cpp
  ../components/radio_core/src/reply_bytes.cpp
  ../components/radio_core/src/dab_signal.cpp
  ../components/radio_core/src/dab_service_list.cpp
  ../components/radio_core/src/dab_events.cpp
  ../components/radio_core/src/dab_linking.cpp
  ../components/radio_core/src/dab_link_store.cpp
  ../components/radio_core/src/dab_link_reader.cpp
  ../components/radio_core/src/follow_desk.cpp
  ../components/radio_core/src/hunt_gate.cpp
  ../components/radio_core/src/fm_follow_policy.cpp
  ../components/radio_core/src/fm_station_identity.cpp
  ../components/radio_core/src/fm_hunt.cpp
  ../components/radio_core/src/fm_following.cpp
  ../components/radio_core/src/dab_return.cpp
  ../components/radio_core/src/dab_follow_policy.cpp
  ../components/radio_core/src/dab_hunt.cpp
  ../components/radio_core/src/dab_following.cpp
  ../components/radio_core/src/af_control_box.cpp
  ../components/radio_core/src/follow_controller.cpp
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
  ../components/radio_core/src/beating_delay.cpp
  ../components/radio_core/src/service_list_box.cpp
  ../components/radio_core/src/boot_sequence.cpp
  ../components/radio_core/src/dab_tuner.cpp
  ../components/radio_core/src/fm_tuner.cpp
  ../components/radio_core/src/fm_seek_link.cpp
  ../components/radio_core/src/station_text.cpp
  ../components/radio_core/src/scan_box.cpp
  ../components/radio_core/src/scan_job_slot.cpp
  ../components/radio_core/src/scan_runner.cpp
  ../components/radio_core/src/scan_commands.cpp
  ../components/radio_core/src/radio_operations.cpp
  ../components/radio_core/src/found_fm.cpp
  ../components/radio_core/src/seek_job.cpp
  ../components/radio_core/src/seek_course.cpp
  ../components/radio_core/src/tune_stamp_box.cpp
  ../components/radio_core/src/adjacent_merge.cpp
  ../components/radio_core/src/fm_hit_job.cpp
  ../components/radio_core/src/scan_skips.cpp
  ../components/radio_core/src/name_order.cpp
  ../components/radio_core/src/fm_name_job.cpp
  ../components/radio_core/src/fm_scan_job.cpp
  ../components/radio_core/src/dab_ensemble_reader.cpp
  ../components/radio_core/src/dab_sweep_job.cpp
  ../components/radio_core/src/service_list_settle.cpp
  ../components/radio_core/src/spectrum_jobs.cpp
  ../components/radio_core/src/test_rssi.cpp
  ../components/radio_core/src/curve_math.cpp
  ../components/radio_core/src/varactor_line.cpp
  ../components/radio_core/src/dab_channel_set.cpp
  ../components/radio_core/src/scan_share.cpp
  ../components/radio_core/src/antenna_curve_job.cpp
  ../components/radio_core/src/tuner_link.cpp
  ../components/radio_core/src/stc_waiter.cpp
  ../components/radio_core/src/boot_status.cpp
  ../components/radio_core/src/health_box.cpp
  ../components/radio_core/src/radio_service.cpp
  ../components/radio_core/src/command_runner.cpp
  ../components/radio_core/src/band_switch.cpp
  ../components/radio_core/src/radio_hardware.cpp
  ../components/radio_core/src/radio_desk.cpp
  ../components/radio_core/src/station_turns.cpp
  ../components/radio_core/src/crystal_box.cpp
  ../components/radio_core/src/trim_search.cpp
  ../components/radio_core/src/crystal_job.cpp
  ../components/radio_core/src/chip_mute.cpp
  ../components/radio_core/src/offset_sampler.cpp
  ../components/radio_core/src/crystal_measurement.cpp
  ../components/radio_core/src/crystal_apply.cpp
  ../components/radio_core/src/crystal_factory.cpp
  ../components/radio_core/src/crystal_calibrator.cpp
  ../components/radio_core/src/radio_tuners.cpp
  ../components/radio_core/src/store_inspector.cpp
  ../components/radio_core/src/radio_brief.cpp
  ../components/radio_core/src/analog_window.cpp
  ../components/radio_core/src/gated_reset_pin.cpp
  ../components/radio_core/src/smode_reset_pin.cpp
  ../components/radio_core/src/store_images.cpp
  ../components/radio_core/src/chosen_images.cpp
  ../components/radio_core/src/switched_images.cpp
  ../components/radio_core/src/gated_spi_device.cpp
  ../components/radio_core/src/running_application.cpp
  ../components/radio_core/src/post_boot_plan.cpp
  ../components/radio_core/src/broadcast_text.cpp
  ../components/radio_core/src/rds_group.cpp
  ../components/radio_core/src/fm_rds_command.cpp
  ../components/radio_core/src/rds_values.cpp
  ../components/radio_core/src/rds_identity.cpp
  ../components/radio_core/src/rds_characters.cpp
  ../components/radio_core/src/ps_assembler.cpp
  ../components/radio_core/src/rt_buffer.cpp
  ../components/radio_core/src/rt_assembler.cpp
  ../components/radio_core/src/rt_plus_reader.cpp
  ../components/radio_core/src/af_list.cpp
  ../components/radio_core/src/af_collector.cpp
  ../components/radio_core/src/ct_tracker.cpp
  ../components/radio_core/src/rds_decoder.cpp
  ../components/radio_core/src/rds_reader.cpp
  ../components/radio_core/src/rds_session.cpp
  ../components/radio_core/src/fm_receiver.cpp
  ../components/radio_core/src/rds_box.cpp
  ../components/radio_core/src/rds_job.cpp
  ../components/radio_core/src/post_boot_configurator.cpp)
target_include_directories(radio_core PUBLIC ../components/radio_core/include)
target_link_libraries(radio_core PUBLIC platform_core core)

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

add_executable(dab_events_tests radio_core/dab_events_tests.cpp)
target_include_directories(dab_events_tests PRIVATE radio_core)
target_link_libraries(dab_events_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_events_tests COMMAND dab_events_tests)

add_executable(dab_linking_tests radio_core/dab_linking_tests.cpp)
target_include_directories(dab_linking_tests PRIVATE radio_core)
target_link_libraries(dab_linking_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_linking_tests COMMAND dab_linking_tests)

add_executable(follow_desk_tests radio_core/follow_desk_tests.cpp)
target_include_directories(follow_desk_tests PRIVATE radio_core)
target_link_libraries(follow_desk_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME follow_desk_tests COMMAND follow_desk_tests)

add_executable(fm_following_tests radio_core/fm_following_tests.cpp)
target_include_directories(fm_following_tests PRIVATE radio_core)
target_link_libraries(fm_following_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_following_tests COMMAND fm_following_tests)

add_executable(dab_following_tests radio_core/dab_following_tests.cpp)
target_include_directories(dab_following_tests PRIVATE radio_core)
target_link_libraries(dab_following_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_following_tests COMMAND dab_following_tests)

add_executable(af_control_box_tests radio_core/af_control_box_tests.cpp)
target_include_directories(af_control_box_tests PRIVATE radio_core)
target_link_libraries(af_control_box_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME af_control_box_tests COMMAND af_control_box_tests)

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
  ../components/radio_health/src/store_member.cpp
  ../components/radio_health/src/xtal_member.cpp
  ../components/radio_health/src/radio_health_section.cpp
  ../components/radio_health/src/mirrored_health.cpp
  ../components/radio_health/src/radio_health_bridge.cpp
  ../components/radio_health/src/rds_health_section.cpp
  ../components/radio_health/src/scan_health_section.cpp
  ../components/radio_health/src/radio_extra_parts.cpp)
target_include_directories(radio_health PUBLIC
  ../components/radio_health/include)
target_link_libraries(radio_health PUBLIC boot_core radio_core)

add_executable(health_member_tests radio_health/health_member_tests.cpp)
target_include_directories(health_member_tests PRIVATE radio_core)
target_link_libraries(health_member_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME health_member_tests COMMAND health_member_tests)

add_executable(store_inspector_tests radio_core/store_inspector_tests.cpp)
target_link_libraries(store_inspector_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME store_inspector_tests COMMAND store_inspector_tests)

add_executable(store_member_tests radio_health/store_member_tests.cpp)
target_include_directories(store_member_tests PRIVATE radio_core)
target_link_libraries(store_member_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME store_member_tests COMMAND store_member_tests)

add_executable(radio_health_section_tests
  radio_health/radio_health_section_tests.cpp)
target_include_directories(radio_health_section_tests PRIVATE radio_core)
target_link_libraries(radio_health_section_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME radio_health_section_tests COMMAND radio_health_section_tests)

add_executable(radio_extra_parts_tests
  radio_health/radio_extra_parts_tests.cpp)
target_include_directories(radio_extra_parts_tests PRIVATE radio_core)
target_link_libraries(radio_extra_parts_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME radio_extra_parts_tests COMMAND radio_extra_parts_tests)

# The health group "radio_extra" that main/ builds.
add_executable(radio_extra_group_tests
  main_glue/radio_extra_group_tests.cpp
  ../main/radio_extra_member.cpp
  ../components/composition/src/late_health_part.cpp)
target_include_directories(radio_extra_group_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/radio_core ../main
  ../components/composition/include)
target_link_libraries(radio_extra_group_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME radio_extra_group_tests COMMAND radio_extra_group_tests)

# The records of the radio as main/ composes them (fe_dab, Q11e).
add_executable(radio_stores_tests
  main_glue/radio_stores_tests.cpp
  ../main/radio_stores.cpp)
target_include_directories(radio_stores_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR} ../main)
target_link_libraries(radio_stores_tests PRIVATE radio_shell_logic
  boot_shell_fakes storage_core GTest::gtest_main)
add_test(NAME radio_stores_tests COMMAND radio_stores_tests)

add_executable(boot_state_tests radio_core/boot_state_tests.cpp)
target_link_libraries(boot_state_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME boot_state_tests COMMAND boot_state_tests)

add_executable(image_streamer_tests radio_core/image_streamer_tests.cpp)
target_include_directories(image_streamer_tests PRIVATE radio_core)
target_link_libraries(image_streamer_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME image_streamer_tests COMMAND image_streamer_tests)

add_executable(property_settings_tests
  radio_core/property_settings_tests.cpp)
target_include_directories(property_settings_tests PRIVATE radio_core)
target_link_libraries(property_settings_tests
  PRIVATE radio_core GTest::gtest_main)
add_test(NAME property_settings_tests COMMAND property_settings_tests)

add_executable(post_boot_tests
  radio_core/post_boot_plan_tests.cpp
  radio_core/post_boot_varactor_tests.cpp
  radio_core/post_boot_configurator_tests.cpp
  radio_core/boot_configuration_tests.cpp)
target_include_directories(post_boot_tests PRIVATE radio_core)
target_link_libraries(post_boot_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME post_boot_tests COMMAND post_boot_tests)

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

add_executable(front_end_switch_tests
  radio_core/front_end_switch_tests.cpp)
target_include_directories(front_end_switch_tests PRIVATE radio_core)
target_link_libraries(front_end_switch_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME front_end_switch_tests COMMAND front_end_switch_tests)

add_executable(radio_service_dab_tests
  radio_core/radio_service_dab_tests.cpp)
target_include_directories(radio_service_dab_tests PRIVATE radio_core)
find_package(Threads REQUIRED)
target_link_libraries(radio_service_dab_tests PRIVATE radio_core
  GTest::gtest_main Threads::Threads)
add_test(NAME radio_service_dab_tests COMMAND radio_service_dab_tests)

add_executable(radio_gates_tests radio_core/radio_gates_tests.cpp)
target_include_directories(radio_gates_tests PRIVATE radio_core)
target_link_libraries(radio_gates_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME radio_gates_tests COMMAND radio_gates_tests)

add_executable(radio_service_analog_tests
  radio_core/radio_service_analog_tests.cpp)
target_include_directories(radio_service_analog_tests PRIVATE radio_core)
target_link_libraries(radio_service_analog_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME radio_service_analog_tests COMMAND radio_service_analog_tests)

add_executable(image_fallback_tests radio_core/image_fallback_tests.cpp)
target_include_directories(image_fallback_tests PRIVATE radio_core)
target_link_libraries(image_fallback_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME image_fallback_tests COMMAND image_fallback_tests)

add_executable(radio_service_fault_tests
  radio_core/radio_service_fault_tests.cpp)
target_include_directories(radio_service_fault_tests PRIVATE radio_core)
target_link_libraries(radio_service_fault_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME radio_service_fault_tests COMMAND radio_service_fault_tests)

add_library(radio_shell_logic
  ../components/radio_shell/src/heartbeat_alive.cpp
  ../components/radio_shell/src/mailbox_slots.cpp
  ../components/radio_shell/src/radio_mailbox.cpp
  ../components/radio_shell/src/radio_task.cpp
  ../components/radio_shell/src/radio_delay.cpp
  ../components/radio_shell/src/store_flash_reader.cpp
  ../components/radio_shell/src/u3_image_file.cpp
  ../components/radio_shell/src/image_mirror.cpp
  ../components/radio_shell/src/radio_parts_board.cpp
  ../components/radio_shell/src/radio_stack.cpp
  ../components/radio_shell/src/nvs_af_settings_store.cpp
  ../components/radio_shell/src/nvs_antenna_store.cpp
  ../components/radio_shell/src/nvs_xtal_store.cpp
  ../components/radio_shell/src/nvs_varactor_store.cpp
  ../components/radio_shell/src/record_state_of.cpp
  ../components/radio_shell/src/eeprom_xtal_record.cpp
  ../components/radio_shell/src/slide_memory_psram.cpp)
target_include_directories(radio_shell_logic PUBLIC
  ../components/radio_shell/include)
target_link_libraries(radio_shell_logic PUBLIC radio_core radio_api
  boot_core boot_shell_logic platform_core boot_shell_logic storage_core)

add_executable(radio_delay_tests radio_shell/radio_delay_tests.cpp)
target_link_libraries(radio_delay_tests PRIVATE radio_shell_logic
  GTest::gtest_main)
add_test(NAME radio_delay_tests COMMAND radio_delay_tests)

add_executable(image_mirror_tests radio_shell/image_mirror_tests.cpp)
target_include_directories(image_mirror_tests PRIVATE radio_core)
target_link_libraries(image_mirror_tests PRIVATE radio_shell_logic
  GTest::gtest_main)
add_test(NAME image_mirror_tests COMMAND image_mirror_tests)

add_executable(store_flash_reader_tests
  radio_shell/store_flash_reader_tests.cpp)
target_link_libraries(store_flash_reader_tests PRIVATE radio_shell_logic
  GTest::gtest_main)
add_test(NAME store_flash_reader_tests COMMAND store_flash_reader_tests)

add_executable(bt_line_tests bt1058/bt_line_tests.cpp)
target_link_libraries(bt_line_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_line_tests COMMAND bt_line_tests)
target_include_directories(bt_line_tests PRIVATE bt1058)

add_library(net_api
  ../components/net_api/src/json_builder.cpp
  ../components/net_api/src/json_format.cpp
  ../components/net_api/src/json_reader.cpp
  ../components/net_api/src/json_scan.cpp
  ../components/net_api/src/json_text.cpp
  ../components/net_api/src/json_value.cpp
  ../components/net_api/src/status_answers.cpp
  ../components/net_api/src/tuner_status_codec.cpp
  ../components/net_api/src/tuner_list_codec.cpp
  ../components/net_api/src/tuner_request_codec.cpp
  ../components/net_api/src/audio_serialize_codec.cpp
  ../components/net_api/src/audio_parse_codec.cpp
  ../components/net_api/src/endpoint_answers.cpp
  ../components/net_api/src/tuner_query_endpoints.cpp
  ../components/net_api/src/tuner_command_endpoints.cpp
  ../components/net_api/src/audio_endpoint.cpp
  ../components/net_api/src/dsp_eeprom_endpoint.cpp
  ../components/net_api/src/diag_codec.cpp
  ../components/net_api/src/diag_endpoint.cpp
  ../components/net_api/src/station_codec.cpp
  ../components/net_api/src/station_endpoints.cpp
  ../components/net_api/src/station_answers.cpp
  ../components/net_api/src/station_reset_endpoint.cpp
  ../components/net_api/src/station_recall.cpp
  ../components/net_api/src/station_tune_endpoint.cpp
  ../components/net_api/src/station_recaller.cpp
  ../components/net_api/src/listen_answers.cpp
  ../components/net_api/src/analog_endpoints.cpp
  ../components/net_api/src/wifi_codec.cpp
  ../components/net_api/src/wifi_endpoints.cpp
  ../components/net_api/src/legacy_recovery_answer.cpp
  ../components/net_api/src/system_codec.cpp
  ../components/net_api/src/power_endpoint.cpp
  ../components/net_api/src/platform_answers.cpp
  ../components/net_api/src/battery_endpoint.cpp
  ../components/net_api/src/battery_declaration.cpp
  ../components/net_api/src/battery_reading_codec.cpp
  ../components/net_api/src/battery_management_codec.cpp
  ../components/net_api/src/electrical_codec.cpp
  ../components/net_api/src/electrical_drain_codec.cpp
  ../components/net_api/src/electrical_endpoint.cpp
  ../components/net_api/src/electrical_history_page.cpp
  ../components/net_api/src/electrical_query.cpp
  ../components/net_api/src/battery_reading_endpoint.cpp
  ../components/net_api/src/timer_codec.cpp
  ../components/net_api/src/sleep_endpoint.cpp
  ../components/net_api/src/local_minute.cpp
  ../components/net_api/src/alarms_endpoints.cpp
  ../components/net_api/src/clock_codec.cpp
  ../components/net_api/src/clock_endpoint.cpp
  ../components/net_api/src/scan_views.cpp
  ../components/net_api/src/scan_codec.cpp
  ../components/net_api/src/scan_endpoints.cpp
  ../components/net_api/src/follow_codec.cpp
  ../components/net_api/src/follow_endpoints.cpp
  ../components/net_api/src/spectrum_codec.cpp
  ../components/net_api/src/spectrum_endpoint.cpp
  ../components/net_api/src/calibration_codec.cpp
  ../components/net_api/src/crystal_json.cpp
  ../components/net_api/src/calibration_endpoints.cpp
  ../components/net_api/src/calibration_failure.cpp
  ../components/net_api/src/job_failure.cpp
  ../components/net_api/src/calibration_job_endpoints.cpp
  ../components/net_api/src/curve_codec.cpp
  ../components/net_api/src/antenna_curve_routes.cpp
  ../components/net_api/src/crystal_job_codec.cpp
  ../components/net_api/src/crystal_job_routes.cpp
  ../components/net_api/src/enhancement_codec.cpp
  ../components/net_api/src/enhancement_endpoints.cpp
  ../components/net_api/src/dsp_answers.cpp
  ../components/net_api/src/meter_codec.cpp
  ../components/net_api/src/meter_endpoints.cpp
  ../components/net_api/src/mixer_serialize_codec.cpp
  ../components/net_api/src/mixer_parse_codec.cpp
  ../components/net_api/src/mixer_json.cpp
  ../components/net_api/src/mixer_endpoint.cpp
  ../components/net_api/src/sound_v6_endpoints.cpp
  ../components/net_api/src/dsp_param_codec.cpp
  ../components/net_api/src/dsp_param_endpoint.cpp
  ../components/net_api/src/dsp_features_parse.cpp
  ../components/net_api/src/dsp_features_serialize.cpp
  ../components/net_api/src/dsp_features_endpoint.cpp
  ../components/net_api/src/preset_types.cpp
  ../components/net_api/src/preset_parse.cpp
  ../components/net_api/src/preset_serialize.cpp
  ../components/net_api/src/preset_endpoints.cpp
  ../components/net_api/src/dsp_bridge_endpoint.cpp
  ../components/net_api/src/esp_i2s_codec.cpp
  ../components/net_api/src/esp_i2s_endpoints.cpp
  ../components/net_api/src/bluetooth_views.cpp
  ../components/net_api/src/bluetooth_answers.cpp
  ../components/net_api/src/bluetooth_codec.cpp
  ../components/net_api/src/bluetooth_query_endpoints.cpp
  ../components/net_api/src/bluetooth_parse.cpp
  ../components/net_api/src/bluetooth_command_endpoints.cpp
  ../components/net_api/src/bluetooth_setting_endpoints.cpp
  ../components/net_api/src/bluetooth_long_endpoints.cpp
  ../components/net_api/src/release_types.cpp
  ../components/net_api/src/release_manifest.cpp
  ../components/net_api/src/site_approval.cpp
  ../components/net_api/src/recovery_member.cpp
  ../components/net_api/src/site_recovery.cpp
  ../components/net_api/src/route_features.cpp
  ../components/net_api/src/safe_ap_name.cpp
  ../components/net_api/src/version_codec.cpp
  ../components/net_api/src/page_source_status.cpp
  ../components/net_api/src/version_endpoint.cpp)
target_include_directories(net_api PUBLIC ../components/net_api/include)
target_link_libraries(net_api PUBLIC commands core boot_core svc_stations svc_clock
  power_core dsp_core bt1058 recovery_core)

add_executable(release_types_tests net_api/release_types_tests.cpp)
target_link_libraries(release_types_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME release_types_tests COMMAND release_types_tests)

add_executable(release_manifest_tests net_api/release_manifest_tests.cpp)
target_link_libraries(release_manifest_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME release_manifest_tests COMMAND release_manifest_tests)

add_executable(site_approval_tests net_api/site_approval_tests.cpp)
target_link_libraries(site_approval_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME site_approval_tests COMMAND site_approval_tests)

add_executable(route_features_tests net_api/route_features_tests.cpp)
target_link_libraries(route_features_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME route_features_tests COMMAND route_features_tests)

add_executable(version_endpoint_tests net_api/version_endpoint_tests.cpp)
target_link_libraries(version_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME version_endpoint_tests COMMAND version_endpoint_tests)

add_library(boot_shell_release
  ../components/boot_shell/src/idf_running_image.cpp
  ../components/boot_shell/src/idf_safe_ap_name.cpp
  ../components/boot_shell/src/wifi_station_address.cpp
  ../components/boot_shell/src/idf_site_fetch.cpp)
target_link_libraries(boot_shell_release PUBLIC net_api boot_shell_logic)

add_executable(idf_running_image_tests
  boot_shell/idf_running_image_tests.cpp)
target_link_libraries(idf_running_image_tests PRIVATE boot_shell_release
  boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_running_image_tests COMMAND idf_running_image_tests)

add_executable(idf_site_fetch_tests
  boot_shell/idf_site_fetch_tests.cpp)
target_link_libraries(idf_site_fetch_tests PRIVATE boot_shell_release
  boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_site_fetch_tests COMMAND idf_site_fetch_tests)

add_executable(idf_safe_ap_name_tests
  boot_shell/idf_safe_ap_name_tests.cpp)
target_link_libraries(idf_safe_ap_name_tests PRIVATE boot_shell_release
  GTest::gtest_main)
add_test(NAME idf_safe_ap_name_tests COMMAND idf_safe_ap_name_tests)

add_executable(wifi_station_address_tests
  boot_shell/wifi_station_address_tests.cpp)
target_link_libraries(wifi_station_address_tests PRIVATE boot_shell_release
  GTest::gtest_main)
add_test(NAME wifi_station_address_tests COMMAND wifi_station_address_tests)

foreach(page update setup radio)
  add_test(NAME ${page}_page_gzip_is_reproducible
    COMMAND ${CMAKE_COMMAND}
      -DPACK=${CMAKE_CURRENT_SOURCE_DIR}/../components/net_shell/gzip_page.cmake
      -DPAGE=${CMAKE_CURRENT_SOURCE_DIR}/../components/net_shell/www/${page}.html
      -DWORK=${CMAKE_CURRENT_BINARY_DIR}/gzip_check_${page}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/net_shell/check_gzip_reproducible.cmake)
endforeach()

add_executable(json_reader_parse_tests net_api/json_reader_parse_tests.cpp)
target_link_libraries(json_reader_parse_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME json_reader_parse_tests COMMAND json_reader_parse_tests)

add_executable(json_object_tests net_api/json_object_tests.cpp)
target_link_libraries(json_object_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME json_object_tests COMMAND json_object_tests)

add_executable(json_builder_tests net_api/json_builder_tests.cpp)
target_link_libraries(json_builder_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME json_builder_tests COMMAND json_builder_tests)

add_executable(status_answers_tests net_api/status_answers_tests.cpp)
target_link_libraries(status_answers_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME status_answers_tests COMMAND status_answers_tests)

add_executable(tuner_status_codec_tests net_api/tuner_status_codec_tests.cpp)
target_link_libraries(tuner_status_codec_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME tuner_status_codec_tests COMMAND tuner_status_codec_tests)

add_executable(tuner_list_codec_tests net_api/tuner_list_codec_tests.cpp)
target_link_libraries(tuner_list_codec_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME tuner_list_codec_tests COMMAND tuner_list_codec_tests)

add_executable(tuner_request_codec_tests net_api/tuner_request_codec_tests.cpp)
target_link_libraries(tuner_request_codec_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME tuner_request_codec_tests COMMAND tuner_request_codec_tests)

add_executable(audio_serialize_tests net_api/audio_serialize_tests.cpp)
target_link_libraries(audio_serialize_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME audio_serialize_tests COMMAND audio_serialize_tests)

add_executable(audio_parse_tests net_api/audio_parse_tests.cpp)
target_link_libraries(audio_parse_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME audio_parse_tests COMMAND audio_parse_tests)

add_executable(bt_power_tests bt1058/bt_power_tests.cpp)
target_include_directories(bt_power_tests PRIVATE bt1058)
target_link_libraries(bt_power_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_power_tests COMMAND bt_power_tests)

# ---- services (chapter 10) -------------------------------------------
# Each part has its own library and tests, so that its writer edits only
# its own block.

# Stations and presets (10.1-10.4).
add_library(svc_stations
  ../components/services/src/station.cpp
  ../components/services/src/station_list.cpp
  ../components/services/src/station_blob_codec.cpp
  ../components/services/src/station_store.cpp
  ../components/services/src/tune_target_codec.cpp)
target_include_directories(svc_stations PUBLIC ../components/services/include)
target_link_libraries(svc_stations PUBLIC core radio_core)

add_executable(station_blob_codec_tests services/station_blob_codec_tests.cpp)
target_link_libraries(station_blob_codec_tests PRIVATE svc_stations
  GTest::gtest_main)
add_test(NAME station_blob_codec_tests COMMAND station_blob_codec_tests)

add_executable(station_store_tests services/station_store_tests.cpp)
target_link_libraries(station_store_tests PRIVATE svc_stations
  GTest::gtest_main)
add_test(NAME station_store_tests COMMAND station_store_tests)

add_executable(station_tests services/station_tests.cpp)
target_link_libraries(station_tests PRIVATE svc_stations GTest::gtest_main)
add_test(NAME station_tests COMMAND station_tests)

add_executable(station_list_tests services/station_list_tests.cpp)
target_link_libraries(station_list_tests PRIVATE svc_stations
  GTest::gtest_main)
add_test(NAME station_list_tests COMMAND station_list_tests)

# Playback memory (10.5-10.6).
# The volume as the stored formats spell it, shared with the alarms.
add_library(svc_stored_volume
  ../components/services/src/stored_volume.cpp)
target_include_directories(svc_stored_volume PUBLIC
  ../components/services/include)
target_link_libraries(svc_stored_volume PUBLIC core)

add_executable(stored_volume_tests services/stored_volume_tests.cpp)
target_link_libraries(stored_volume_tests PRIVATE svc_stored_volume
  GTest::gtest_main)
add_test(NAME stored_volume_tests COMMAND stored_volume_tests)

add_library(svc_playback
  ../components/services/src/playback_state.cpp
  ../components/services/src/playback_codec.cpp
  ../components/services/src/playback_memory.cpp
  ../components/services/src/last_station_memory.cpp
  ../components/services/src/playback_resume.cpp
  ../components/services/src/resume_ramp.cpp)
target_include_directories(svc_playback PUBLIC ../components/services/include)
target_link_libraries(svc_playback PUBLIC svc_stations svc_stored_volume
  core)

add_executable(playback_state_tests services/playback_state_tests.cpp)
target_link_libraries(playback_state_tests PRIVATE svc_playback
  GTest::gtest_main)
add_test(NAME playback_state_tests COMMAND playback_state_tests)

add_executable(playback_codec_tests services/playback_codec_tests.cpp)
target_link_libraries(playback_codec_tests PRIVATE svc_playback
  GTest::gtest_main)
add_test(NAME playback_codec_tests COMMAND playback_codec_tests)

add_executable(playback_memory_tests services/playback_memory_tests.cpp)
target_link_libraries(playback_memory_tests PRIVATE svc_playback
  GTest::gtest_main)
add_test(NAME playback_memory_tests COMMAND playback_memory_tests)

add_executable(last_station_memory_tests
  services/last_station_memory_tests.cpp)
target_link_libraries(last_station_memory_tests PRIVATE svc_playback
  GTest::gtest_main)
add_test(NAME last_station_memory_tests COMMAND last_station_memory_tests)

add_executable(playback_resume_tests services/playback_resume_tests.cpp)
target_link_libraries(playback_resume_tests PRIVATE svc_playback
  GTest::gtest_main)
add_test(NAME playback_resume_tests COMMAND playback_resume_tests)

add_executable(locked_playback_memory_tests
  services_shell/locked_playback_memory_tests.cpp
  ../components/services_shell/src/locked_playback_memory.cpp)
target_include_directories(locked_playback_memory_tests PRIVATE
  ../components/services_shell/include)
target_link_libraries(locked_playback_memory_tests PRIVATE svc_playback
  GTest::gtest_main)
add_test(NAME locked_playback_memory_tests
  COMMAND locked_playback_memory_tests)

# Source selection (10.7).
add_library(svc_source
  ../components/services/src/source_selector.cpp
  ../components/services/src/output_gate.cpp
  ../components/services/src/switch_policy.cpp
  ../components/services/src/route_keeper.cpp
  ../components/services/src/source_selectability.cpp)
target_include_directories(svc_source PUBLIC ../components/services/include)
target_link_libraries(svc_source PUBLIC core radio_core)

add_executable(source_selector_tests services/source_selector_tests.cpp
  services/source_selectability_tests.cpp
  services/source_selector_leave_tests.cpp)
target_link_libraries(source_selector_tests PRIVATE svc_source
  svc_playback GTest::gtest_main)
add_test(NAME source_selector_tests COMMAND source_selector_tests)

add_executable(source_sequence_tests services/source_sequence_tests.cpp)
target_link_libraries(source_sequence_tests PRIVATE svc_source
  GTest::gtest_main)
add_test(NAME source_sequence_tests COMMAND source_sequence_tests)

add_executable(source_switch_policy_tests
  services/source_switch_policy_tests.cpp)
target_link_libraries(source_switch_policy_tests PRIVATE svc_source
  GTest::gtest_main)
add_test(NAME source_switch_policy_tests
  COMMAND source_switch_policy_tests)

add_executable(source_concurrency_tests
  services/source_concurrency_tests.cpp)
target_link_libraries(source_concurrency_tests PRIVATE svc_source
  GTest::gtest_main)
add_test(NAME source_concurrency_tests COMMAND source_concurrency_tests)
add_executable(port_fakes_tests net_api/port_fakes_tests.cpp)
target_link_libraries(port_fakes_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME port_fakes_tests COMMAND port_fakes_tests)

add_executable(http_unavailable_tests boot_shell/http_unavailable_tests.cpp)
target_link_libraries(http_unavailable_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME http_unavailable_tests COMMAND http_unavailable_tests)

add_executable(endpoint_answers_tests net_api/endpoint_answers_tests.cpp)
target_link_libraries(endpoint_answers_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME endpoint_answers_tests COMMAND endpoint_answers_tests)

add_executable(tuner_query_endpoint_tests net_api/tuner_query_endpoint_tests.cpp)
target_link_libraries(tuner_query_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME tuner_query_endpoint_tests COMMAND tuner_query_endpoint_tests)

add_executable(tuner_command_endpoint_tests net_api/tuner_command_endpoint_tests.cpp)
target_link_libraries(tuner_command_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME tuner_command_endpoint_tests COMMAND tuner_command_endpoint_tests)

add_executable(audio_endpoint_tests net_api/audio_endpoint_tests.cpp)
target_link_libraries(audio_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME audio_endpoint_tests COMMAND audio_endpoint_tests)

add_executable(app_identity_tests boot_core/app_identity_tests.cpp)
target_link_libraries(app_identity_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME app_identity_tests COMMAND app_identity_tests)

add_executable(health_identity_tests boot_core/health_identity_tests.cpp)
target_link_libraries(health_identity_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME health_identity_tests COMMAND health_identity_tests)

add_executable(diag_codec_tests net_api/diag_codec_tests.cpp)
target_link_libraries(diag_codec_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME diag_codec_tests COMMAND diag_codec_tests)

add_executable(diag_endpoint_tests net_api/diag_endpoint_tests.cpp)
target_link_libraries(diag_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME diag_endpoint_tests COMMAND diag_endpoint_tests)

add_executable(endpoint_route_limit_tests
  boot_shell/endpoint_route_limit_tests.cpp)
target_link_libraries(endpoint_route_limit_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME endpoint_route_limit_tests COMMAND endpoint_route_limit_tests)

add_executable(analog_endpoint_tests net_api/analog_endpoint_tests.cpp)
target_include_directories(analog_endpoint_tests PRIVATE platform_core)
target_link_libraries(analog_endpoint_tests PRIVATE net_api power_core
  GTest::gtest_main)
add_test(NAME analog_endpoint_tests COMMAND analog_endpoint_tests)
add_executable(listen_stop_endpoint_tests net_api/listen_stop_endpoint_tests.cpp)
target_link_libraries(listen_stop_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME listen_stop_endpoint_tests COMMAND listen_stop_endpoint_tests)

add_executable(bluetooth_query_tests net_api/bluetooth_query_tests.cpp)
target_link_libraries(bluetooth_query_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME bluetooth_query_tests COMMAND bluetooth_query_tests)

add_executable(bluetooth_command_tests
  net_api/bluetooth_command_tests.cpp)
target_link_libraries(bluetooth_command_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME bluetooth_command_tests COMMAND bluetooth_command_tests)

add_executable(bluetooth_long_tests net_api/bluetooth_long_tests.cpp)
target_link_libraries(bluetooth_long_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME bluetooth_long_tests COMMAND bluetooth_long_tests)

add_executable(wifi_endpoint_tests net_api/wifi_endpoint_tests.cpp)
target_link_libraries(wifi_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME wifi_endpoint_tests COMMAND wifi_endpoint_tests)

add_executable(legacy_recovery_answer_tests
  net_api/legacy_recovery_answer_tests.cpp)
target_link_libraries(legacy_recovery_answer_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME legacy_recovery_answer_tests
  COMMAND legacy_recovery_answer_tests)

add_executable(power_endpoint_tests net_api/power_endpoint_tests.cpp)
target_link_libraries(power_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME power_endpoint_tests COMMAND power_endpoint_tests)

add_executable(battery_endpoint_tests net_api/battery_endpoint_tests.cpp)
target_include_directories(battery_endpoint_tests PRIVATE power_core)
target_link_libraries(battery_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME battery_endpoint_tests COMMAND battery_endpoint_tests)

add_executable(battery_declaration_tests
  net_api/battery_declaration_tests.cpp)
target_include_directories(battery_declaration_tests PRIVATE power_core
  platform_core)
target_link_libraries(battery_declaration_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME battery_declaration_tests COMMAND battery_declaration_tests)

add_executable(battery_reading_tests net_api/battery_reading_tests.cpp)
target_include_directories(battery_reading_tests PRIVATE power_core)
target_link_libraries(battery_reading_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME battery_reading_tests COMMAND battery_reading_tests)

add_executable(enhancement_endpoint_tests
  net_api/enhancement_endpoint_tests.cpp)
target_link_libraries(enhancement_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME enhancement_endpoint_tests COMMAND enhancement_endpoint_tests)

add_executable(mixer_endpoint_tests net_api/mixer_endpoint_tests.cpp)
target_link_libraries(mixer_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME mixer_endpoint_tests COMMAND mixer_endpoint_tests)
add_executable(sound_v6_endpoint_tests net_api/sound_v6_endpoint_tests.cpp)
target_link_libraries(sound_v6_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME sound_v6_endpoint_tests COMMAND sound_v6_endpoint_tests)

add_executable(meter_endpoint_tests net_api/meter_endpoint_tests.cpp)
target_link_libraries(meter_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME meter_endpoint_tests COMMAND meter_endpoint_tests)

add_executable(dsp_param_endpoint_tests
  net_api/dsp_param_endpoint_tests.cpp)
target_link_libraries(dsp_param_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME dsp_param_endpoint_tests COMMAND dsp_param_endpoint_tests)

add_executable(dsp_features_endpoint_tests
  net_api/dsp_features_endpoint_tests.cpp)
target_link_libraries(dsp_features_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME dsp_features_endpoint_tests
  COMMAND dsp_features_endpoint_tests)

add_executable(preset_endpoint_tests net_api/preset_endpoint_tests.cpp)
target_link_libraries(preset_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME preset_endpoint_tests COMMAND preset_endpoint_tests)

add_executable(dsp_bridge_endpoint_tests
  net_api/dsp_bridge_endpoint_tests.cpp)
target_link_libraries(dsp_bridge_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME dsp_bridge_endpoint_tests COMMAND dsp_bridge_endpoint_tests)

add_executable(esp_i2s_endpoint_tests
  net_api/esp_i2s_endpoint_tests.cpp)
target_link_libraries(esp_i2s_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME esp_i2s_endpoint_tests COMMAND esp_i2s_endpoint_tests)

add_executable(sleep_endpoint_tests net_api/sleep_endpoint_tests.cpp)
target_link_libraries(sleep_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME sleep_endpoint_tests COMMAND sleep_endpoint_tests)

add_executable(alarms_endpoint_tests net_api/alarms_endpoint_tests.cpp)
target_link_libraries(alarms_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME alarms_endpoint_tests COMMAND alarms_endpoint_tests)

add_executable(clock_endpoint_tests net_api/clock_endpoint_tests.cpp)
target_link_libraries(clock_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME clock_endpoint_tests COMMAND clock_endpoint_tests)

add_executable(route_table_tests net_api/route_table_tests.cpp)
target_link_libraries(route_table_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME route_table_tests COMMAND route_table_tests)

add_executable(route_inventory_tests net_api/route_inventory_tests.cpp)
target_link_libraries(route_inventory_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME route_inventory_tests COMMAND route_inventory_tests)

add_library(net_shell_logic
  ../components/net_shell/src/api_server.cpp
  ../components/net_shell/src/long_route.cpp
  ../components/net_shell/src/slide_route.cpp
  ../components/net_shell/src/static_page_route.cpp
  ../components/net_shell/src/long_worker_task.cpp
  ../components/net_shell/src/mdns_announcer.cpp
  ../components/net_shell/src/page_tag.cpp
  ../components/net_shell/src/page_envelope.cpp
  ../components/net_shell/src/double_buffered_page.cpp
  ../components/net_shell/src/page_source_cell.cpp)
target_include_directories(net_shell_logic PUBLIC
  ../components/net_shell/include)
target_link_libraries(net_shell_logic PUBLIC core net_api boot_shell_logic)

add_executable(page_envelope_tests net_shell/page_envelope_tests.cpp)
target_link_libraries(page_envelope_tests PRIVATE net_shell_logic
  GTest::gtest_main)
add_test(NAME page_envelope_tests COMMAND page_envelope_tests)

add_executable(double_buffered_page_tests
  net_shell/double_buffered_page_tests.cpp)
target_link_libraries(double_buffered_page_tests PRIVATE net_shell_logic
  GTest::gtest_main Threads::Threads)
add_test(NAME double_buffered_page_tests COMMAND double_buffered_page_tests)

add_executable(page_source_cell_tests net_shell/page_source_cell_tests.cpp)
target_link_libraries(page_source_cell_tests PRIVATE net_shell_logic
  GTest::gtest_main Threads::Threads)
add_test(NAME page_source_cell_tests COMMAND page_source_cell_tests)

add_executable(api_server_tests net_shell/api_server_tests.cpp)
target_include_directories(api_server_tests PRIVATE net_api boot_shell
  power_core boot_core)
target_link_libraries(api_server_tests PRIVATE net_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME api_server_tests COMMAND api_server_tests)

add_executable(bluetooth_server_tests net_shell/bluetooth_server_tests.cpp)
target_include_directories(bluetooth_server_tests PRIVATE net_api boot_shell
  power_core boot_core)
target_link_libraries(bluetooth_server_tests PRIVATE net_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME bluetooth_server_tests COMMAND bluetooth_server_tests)

add_executable(page_server_tests net_shell/page_server_tests.cpp)
target_include_directories(page_server_tests PRIVATE net_api boot_shell
  power_core boot_core)
target_link_libraries(page_server_tests PRIVATE net_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME page_server_tests COMMAND page_server_tests)

add_executable(long_route_tests net_shell/long_route_tests.cpp)
target_include_directories(long_route_tests PRIVATE boot_shell)
target_link_libraries(long_route_tests PRIVATE net_shell_logic
  boot_shell_fakes GTest::gtest_main Threads::Threads)
add_test(NAME long_route_tests COMMAND long_route_tests)

add_executable(long_worker_job_tests net_shell/long_worker_job_tests.cpp)
target_include_directories(long_worker_job_tests PRIVATE boot_shell)
target_link_libraries(long_worker_job_tests PRIVATE net_shell_logic
  boot_shell_fakes GTest::gtest_main Threads::Threads)
add_test(NAME long_worker_job_tests COMMAND long_worker_job_tests)

add_executable(mdns_announcer_tests net_shell/mdns_announcer_tests.cpp)
target_link_libraries(mdns_announcer_tests PRIVATE net_shell_logic
  GTest::gtest_main)
add_test(NAME mdns_announcer_tests COMMAND mdns_announcer_tests)

target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_pairing_window.cpp
  ../components/bt1058/src/a2dp_tracker.cpp)

add_executable(bt_pairing_tests bt1058/bt_pairing_tests.cpp)
target_include_directories(bt_pairing_tests PRIVATE bt1058)
target_link_libraries(bt_pairing_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_pairing_tests COMMAND bt_pairing_tests)

add_executable(bt_settings_tests bt1058/bt_settings_tests.cpp)
target_include_directories(bt_settings_tests PRIVATE bt1058)
target_link_libraries(bt_settings_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_settings_tests COMMAND bt_settings_tests)

# Storage (chapter 4): identities.
add_library(storage_core
  ../components/storage_core/src/jedec_id.cpp
  ../components/storage_core/src/eui64.cpp
  ../components/storage_core/src/write_plan.cpp
  ../components/storage_core/src/eeprom24.cpp
  ../components/storage_core/src/fs_mount.cpp
  ../components/storage_core/src/u3_address.cpp
  ../components/storage_core/src/content_limit.cpp
  ../components/storage_core/src/u3_pad_lock.cpp
  ../components/storage_core/src/flash_session.cpp)
target_include_directories(storage_core PUBLIC
  ../components/storage_core/include)
target_link_libraries(storage_core PUBLIC platform_core core)

add_executable(u3_types_tests storage_core/u3_types_tests.cpp)
target_link_libraries(u3_types_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME u3_types_tests COMMAND u3_types_tests)

add_executable(flash_session_tests storage_core/flash_session_tests.cpp)
target_link_libraries(flash_session_tests PRIVATE storage_core
  GTest::gtest_main)
add_test(NAME flash_session_tests COMMAND flash_session_tests)

add_executable(jedec_id_tests storage_core/jedec_id_tests.cpp)
target_link_libraries(jedec_id_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME jedec_id_tests COMMAND jedec_id_tests)

add_executable(eui64_tests storage_core/eui64_tests.cpp)
target_link_libraries(eui64_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME eui64_tests COMMAND eui64_tests)

add_executable(write_plan_tests storage_core/write_plan_tests.cpp)
target_link_libraries(write_plan_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME write_plan_tests COMMAND write_plan_tests)

add_executable(eeprom24_tests storage_core/eeprom24_tests.cpp)
target_link_libraries(eeprom24_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME eeprom24_tests COMMAND eeprom24_tests)

add_executable(fs_mount_tests storage_core/fs_mount_tests.cpp)
target_include_directories(fs_mount_tests PRIVATE platform_core)
target_link_libraries(fs_mount_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME fs_mount_tests COMMAND fs_mount_tests)

# Sample that says whether U3 is blank.
target_sources(storage_core PRIVATE
  ../components/storage_core/src/fs_blank.cpp)

add_executable(fs_blank_tests storage_core/fs_blank_tests.cpp)
target_link_libraries(fs_blank_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME fs_blank_tests COMMAND fs_blank_tests)

# Image verification (chapter 4).
target_sources(storage_core PRIVATE
  ../components/storage_core/src/crc32.cpp
  ../components/storage_core/src/image_verifier.cpp)

add_executable(storage_image_verifier_tests
  storage_core/image_verifier_tests.cpp)
target_include_directories(storage_image_verifier_tests PRIVATE storage_core)
target_link_libraries(storage_image_verifier_tests PRIVATE storage_core
  GTest::gtest_main)
add_test(NAME storage_image_verifier_tests
  COMMAND storage_image_verifier_tests)

# SPI NOR flash driver (chapter 4).
target_sources(storage_core PRIVATE
  ../components/storage_core/src/spi_nor_flash.cpp)

add_executable(spi_nor_flash_tests storage_core/spi_nor_flash_tests.cpp)
target_link_libraries(spi_nor_flash_tests PRIVATE storage_core
  GTest::gtest_main)
add_test(NAME spi_nor_flash_tests COMMAND spi_nor_flash_tests)

# Bring-up and probe of U3 (filesystem).
target_sources(storage_core PRIVATE
  ../components/storage_core/src/flash_bring_up.cpp
  ../components/storage_core/src/u3_prober.cpp)

add_executable(u3_prober_tests storage_core/u3_prober_tests.cpp)
target_link_libraries(u3_prober_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME u3_prober_tests COMMAND u3_prober_tests)

# Whole-file store of the filesystem.
target_sources(storage_core PRIVATE
  ../components/storage_core/src/file_name.cpp
  ../components/storage_core/src/file_store.cpp
  ../components/storage_core/src/file_room.cpp
  ../components/storage_core/src/fs_file_reader.cpp
  ../components/storage_core/src/fs_file_writer.cpp
  ../components/storage_core/src/mounted_hook.cpp)

add_executable(fs_file_ports_tests storage_core/fs_file_ports_tests.cpp)
target_link_libraries(fs_file_ports_tests PRIVATE storage_core
  GTest::gtest_main)
add_test(NAME fs_file_ports_tests COMMAND fs_file_ports_tests)

add_executable(file_store_tests storage_core/file_store_tests.cpp)
target_link_libraries(file_store_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME file_store_tests COMMAND file_store_tests)

# Filesystem service: one task mounts and formats, any task uses files.
target_sources(storage_core PRIVATE
  ../components/storage_core/src/format_slot.cpp
  ../components/storage_core/src/fs_service.cpp)

target_sources(storage_core PRIVATE
  ../components/storage_core/src/fs_worker.cpp)

add_executable(fs_worker_tests storage_core/fs_worker_tests.cpp)
target_include_directories(fs_worker_tests PRIVATE platform_core)
find_package(Threads REQUIRED)
target_link_libraries(fs_worker_tests PRIVATE storage_core
  GTest::gtest_main Threads::Threads)
add_test(NAME fs_worker_tests COMMAND fs_worker_tests)

add_executable(fs_service_tests storage_core/fs_service_tests.cpp)
target_include_directories(fs_service_tests PRIVATE platform_core)
find_package(Threads REQUIRED)
target_link_libraries(fs_service_tests PRIVATE storage_core
  GTest::gtest_main Threads::Threads)
add_test(NAME fs_service_tests COMMAND fs_service_tests)

add_executable(fs_service_blank_tests
  storage_core/fs_service_blank_tests.cpp)
target_include_directories(fs_service_blank_tests PRIVATE platform_core)
target_link_libraries(fs_service_blank_tests PRIVATE storage_core
  GTest::gtest_main)
add_test(NAME fs_service_blank_tests COMMAND fs_service_blank_tests)

add_executable(format_progress_tests storage_core/format_progress_tests.cpp)
target_include_directories(format_progress_tests PRIVATE platform_core)
target_link_libraries(format_progress_tests PRIVATE storage_core
  GTest::gtest_main)
add_test(NAME format_progress_tests COMMAND format_progress_tests)

# File adapter of the filesystem, on a temporary directory.
add_library(storage_posix_io
  ../components/storage_shell/src/posix_file_io.cpp
  ../components/storage_shell/src/posix_paths.cpp
  ../components/storage_shell/src/posix_temp_file.cpp)
target_include_directories(storage_posix_io PUBLIC
  ../components/storage_shell/include)
target_link_libraries(storage_posix_io PUBLIC storage_core)

add_executable(posix_file_io_tests storage_shell/posix_file_io_tests.cpp)
target_link_libraries(posix_file_io_tests PRIVATE storage_posix_io
  GTest::gtest_main)
add_test(NAME posix_file_io_tests COMMAND posix_file_io_tests)

# Hand-over of U3 to esp_flash, over a fake of its calls.
add_library(storage_attach
  ../components/storage_shell/src/external_flash_attach.cpp
  ../components/storage_shell/src/esp_flash_identity.cpp)
target_include_directories(storage_attach PUBLIC
  ../components/storage_shell/include)
target_link_libraries(storage_attach PUBLIC storage_core)

add_executable(external_flash_attach_tests
  storage_shell/external_flash_attach_tests.cpp)
target_link_libraries(external_flash_attach_tests PRIVATE storage_attach
  GTest::gtest_main)
add_test(NAME external_flash_attach_tests
  COMMAND external_flash_attach_tests)

# The volume over esp_littlefs, over fakes of the attach and the library.
add_library(storage_volume
  ../components/storage_shell/src/littlefs_volume.cpp)
target_include_directories(storage_volume PUBLIC
  ../components/storage_shell/include)
target_link_libraries(storage_volume PUBLIC storage_core)

add_executable(littlefs_volume_tests
  storage_shell/littlefs_volume_tests.cpp)
target_include_directories(littlefs_volume_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(littlefs_volume_tests PRIVATE storage_volume
  GTest::gtest_main)
add_test(NAME littlefs_volume_tests COMMAND littlefs_volume_tests)

add_executable(no_format_on_mount_tests
  storage_core/no_format_on_mount_tests.cpp)
target_compile_definitions(no_format_on_mount_tests PRIVATE
  DIGIRADIO_COMPONENTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../components"
  DIGIRADIO_MAIN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../main")
target_link_libraries(no_format_on_mount_tests PRIVATE GTest::gtest_main)
add_test(NAME no_format_on_mount_tests COMMAND no_format_on_mount_tests)

# Commanded format of the filesystem over HTTP.
target_sources(net_api PRIVATE ../components/net_api/src/fs_format_endpoint.cpp)

add_executable(fs_format_endpoint_tests net_api/fs_format_endpoint_tests.cpp)
target_link_libraries(fs_format_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME fs_format_endpoint_tests COMMAND fs_format_endpoint_tests)

# Filesystem in health, diag and the HTTP and update ports.
add_library(storage_health
  ../components/storage_health/src/fs_health_section.cpp
  ../components/storage_health/src/fs_diag_check.cpp
  ../components/storage_health/src/fs_control.cpp
  ../components/storage_health/src/late_fs_control.cpp)
target_include_directories(storage_health PUBLIC
  ../components/storage_health/include)
target_link_libraries(storage_health PUBLIC storage_core boot_core net_api)

add_executable(fs_health_tests storage_health/fs_health_tests.cpp)
target_include_directories(fs_health_tests PRIVATE storage_core platform_core)
target_link_libraries(fs_health_tests PRIVATE storage_health
  GTest::gtest_main)
add_test(NAME fs_health_tests COMMAND fs_health_tests)

# Services NVS adapter (10.8).
add_library(svc_shell_lib
  ../components/services_shell/src/nvs_services_store.cpp)
target_include_directories(svc_shell_lib PUBLIC
  ../components/services_shell/include
  ../components/services/include)
target_link_libraries(svc_shell_lib PUBLIC core radio_core boot_shell_logic)

add_executable(nvs_services_store_tests
  services_shell/nvs_services_store_tests.cpp)
target_link_libraries(nvs_services_store_tests PRIVATE svc_shell_lib
  boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_services_store_tests COMMAND nvs_services_store_tests)

add_executable(no_whole_erase_tests services_shell/no_whole_erase_tests.cpp)
target_compile_definitions(no_whole_erase_tests PRIVATE
  DIGIRADIO_COMPONENTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../components")
target_link_libraries(no_whole_erase_tests PRIVATE GTest::gtest_main)
add_test(NAME no_whole_erase_tests COMMAND no_whole_erase_tests)
# Only the command layer may ask for a command token.
add_test(NAME command_authority_callers COMMAND ${CMAKE_COMMAND}
  -DROOT=${CMAKE_CURRENT_SOURCE_DIR}/..
  -P ${CMAKE_CURRENT_SOURCE_DIR}/check_command_callers.cmake)
# SPDIF_TX_EN and TX_PWR have one user; no other control register write
# appears.
add_test(NAME toslink_register_users COMMAND ${CMAKE_COMMAND}
  -DROOT=${CMAKE_CURRENT_SOURCE_DIR}/..
  -P ${CMAKE_CURRENT_SOURCE_DIR}/check_toslink_register_users.cmake)
# The check refuses a second writer of TX_PWR (toslink_check_fixture).
foreach(refusal IN ITEMS "names TX_PWR" "writes a control register")
  string(REPLACE " " "_" refusal_name "${refusal}")
  add_test(NAME toslink_register_refuses_${refusal_name}
    COMMAND ${CMAKE_COMMAND}
    -DROOT=${CMAKE_CURRENT_SOURCE_DIR}/toslink_check_fixture
    -P ${CMAKE_CURRENT_SOURCE_DIR}/check_toslink_register_users.cmake)
  set_tests_properties(toslink_register_refuses_${refusal_name} PROPERTIES
    PASS_REGULAR_EXPRESSION "second_pin_writer.cpp ${refusal}")
endforeach()
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_command_channel.cpp)

add_executable(bt_channel_tests bt1058/bt_channel_tests.cpp)
target_include_directories(bt_channel_tests PRIVATE bt1058)
target_link_libraries(bt_channel_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_channel_tests COMMAND bt_channel_tests)

# Alarms (10.11-10.12).
add_library(svc_alarms
  ../components/services/src/alarm.cpp
  ../components/services/src/alarm_schedule.cpp
  ../components/services/src/alarm_schedule_codec.cpp
  ../components/services/src/alarm_ramp.cpp)
target_include_directories(svc_alarms PUBLIC ../components/services/include)
target_link_libraries(svc_alarms PUBLIC svc_stations svc_stored_volume)

add_executable(alarm_tests services/alarm_tests.cpp)
target_link_libraries(alarm_tests PRIVATE svc_alarms GTest::gtest_main)
add_test(NAME alarm_tests COMMAND alarm_tests)

add_executable(alarm_schedule_tests services/alarm_schedule_tests.cpp)
target_link_libraries(alarm_schedule_tests PRIVATE svc_alarms
  GTest::gtest_main)
add_test(NAME alarm_schedule_tests COMMAND alarm_schedule_tests)

add_executable(alarm_schedule_codec_tests
  services/alarm_schedule_codec_tests.cpp)
target_link_libraries(alarm_schedule_codec_tests PRIVATE svc_alarms
  GTest::gtest_main)
add_test(NAME alarm_schedule_codec_tests COMMAND alarm_schedule_codec_tests)

add_executable(alarm_ramp_tests services/alarm_ramp_tests.cpp)
target_link_libraries(alarm_ramp_tests PRIVATE svc_alarms GTest::gtest_main)
add_test(NAME alarm_ramp_tests COMMAND alarm_ramp_tests)
# Clock and sleep timer (10.10, 10.13).
add_library(svc_clock
  ../components/services/src/rome_time.cpp
  ../components/services/src/clock.cpp
  ../components/services/src/sleep_timer.cpp
  ../components/services/src/sleep_fade.cpp)
target_include_directories(svc_clock PUBLIC ../components/services/include)
target_link_libraries(svc_clock PUBLIC core)

add_executable(civil_calendar_tests services/civil_calendar_tests.cpp)
target_link_libraries(civil_calendar_tests PRIVATE svc_clock GTest::gtest_main)
add_test(NAME civil_calendar_tests COMMAND civil_calendar_tests)

add_executable(rome_time_tests services/rome_time_tests.cpp)
target_link_libraries(rome_time_tests PRIVATE svc_clock GTest::gtest_main)
add_test(NAME rome_time_tests COMMAND rome_time_tests)

add_executable(clock_tests services/clock_tests.cpp)
target_link_libraries(clock_tests PRIVATE svc_clock GTest::gtest_main)
add_test(NAME clock_tests COMMAND clock_tests)

add_executable(sleep_timer_tests services/sleep_timer_tests.cpp)
target_link_libraries(sleep_timer_tests PRIVATE svc_clock GTest::gtest_main)
add_test(NAME sleep_timer_tests COMMAND sleep_timer_tests)

add_executable(sleep_fade_tests services/sleep_fade_tests.cpp)
target_link_libraries(sleep_fade_tests PRIVATE svc_clock GTest::gtest_main)
add_test(NAME sleep_fade_tests COMMAND sleep_fade_tests)

add_library(svc_sleep
  ../components/services/src/sleep_output.cpp
  ../components/services/src/sleep_desk.cpp
  ../components/services/src/sleep_runner.cpp)
target_link_libraries(svc_sleep PUBLIC svc_clock svc_playback)

add_executable(sleep_output_tests services/sleep_output_tests.cpp)
target_link_libraries(sleep_output_tests PRIVATE svc_sleep GTest::gtest_main)
add_test(NAME sleep_output_tests COMMAND sleep_output_tests)

add_executable(sleep_desk_tests services/sleep_desk_tests.cpp)
target_link_libraries(sleep_desk_tests PRIVATE svc_sleep GTest::gtest_main)
add_test(NAME sleep_desk_tests COMMAND sleep_desk_tests)

add_executable(sleep_runner_tests services/sleep_runner_tests.cpp)
target_link_libraries(sleep_runner_tests PRIVATE svc_sleep GTest::gtest_main)
add_test(NAME sleep_runner_tests COMMAND sleep_runner_tests)

add_executable(sleep_end_tests services/sleep_end_tests.cpp)
target_link_libraries(sleep_end_tests PRIVATE svc_sleep GTest::gtest_main)
add_test(NAME sleep_end_tests COMMAND sleep_end_tests)

add_library(svc_sleep_shell
  ../components/services_shell/src/sleep_health_part.cpp)
target_include_directories(svc_sleep_shell PUBLIC
  ../components/services_shell/include)
target_link_libraries(svc_sleep_shell PUBLIC svc_sleep boot_core)

add_executable(sleep_health_part_tests
  services_shell/sleep_health_part_tests.cpp)
target_link_libraries(sleep_health_part_tests PRIVATE svc_sleep_shell net_api
  GTest::gtest_main)
add_test(NAME sleep_health_part_tests COMMAND sleep_health_part_tests)
# ---- audio_io (chapter 8) ----
add_library(aio_lib
  ../components/audio_io/src/i2s_link_config.cpp
  ../components/audio_io/src/i2s_link.cpp)

target_include_directories(aio_lib PUBLIC ../components/audio_io/include)
target_link_libraries(aio_lib PUBLIC platform_core core)

add_executable(i2s_link_config_tests audio_io/i2s_link_config_tests.cpp)
target_link_libraries(i2s_link_config_tests PRIVATE aio_lib GTest::gtest_main)
add_test(NAME i2s_link_config_tests COMMAND i2s_link_config_tests)

add_executable(i2s_link_tests audio_io/i2s_link_tests.cpp)
target_include_directories(i2s_link_tests PRIVATE platform_core)
target_link_libraries(i2s_link_tests PRIVATE aio_lib GTest::gtest_main)
add_test(NAME i2s_link_tests COMMAND i2s_link_tests)

add_executable(i2s_link_io_tests audio_io/i2s_link_io_tests.cpp)
target_include_directories(i2s_link_io_tests PRIVATE platform_core)
target_link_libraries(i2s_link_io_tests PRIVATE aio_lib GTest::gtest_main)
add_test(NAME i2s_link_io_tests COMMAND i2s_link_io_tests)

target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_link_watch.cpp
  ../components/bt1058/src/bt_settings_supervisor.cpp
  ../components/bt1058/src/bt_module_session.cpp
  ../components/bt1058/src/bt1058_service.cpp)
target_link_libraries(bt1058 PUBLIC boot_core platform_core)

add_executable(bt_session_tests bt1058/bt_session_tests.cpp)
target_include_directories(bt_session_tests PRIVATE bt1058)
target_link_libraries(bt_session_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_session_tests COMMAND bt_session_tests)

add_executable(bt_service_tests bt1058/bt_service_tests.cpp)
target_include_directories(bt_service_tests PRIVATE bt1058)
target_link_libraries(bt_service_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_service_tests COMMAND bt_service_tests)
add_executable(radio_brief_tests radio_core/radio_brief_tests.cpp)
target_include_directories(radio_brief_tests PRIVATE radio_core)
target_link_libraries(radio_brief_tests PRIVATE radio_core GTest::gtest_main
  Threads::Threads)
add_test(NAME radio_brief_tests COMMAND radio_brief_tests)

add_library(radio_api
  ../components/radio_api/src/port_failure_map.cpp
  ../components/radio_api/src/tuner_view_map.cpp
  ../components/radio_api/src/tuner_control_adapter.cpp
  ../components/radio_api/src/scan_call.cpp
  ../components/radio_api/src/scan_view_map.cpp
  ../components/radio_api/src/radio_scan_adapter.cpp
  ../components/radio_api/src/xtal_diag.cpp
  ../components/radio_api/src/calibration_map.cpp
  ../components/radio_api/src/calibration_control_adapter.cpp
  ../components/radio_api/src/crystal_proposal_memory.cpp
  ../components/radio_api/src/af_follow_adapter.cpp
  ../components/radio_api/src/signal_meter_adapter.cpp
  ../components/radio_api/src/slide_store_adapter.cpp
  ../components/radio_api/src/curve_view_map.cpp
  ../components/radio_api/src/antenna_curve_adapter.cpp
  ../components/radio_api/src/crystal_job_view_map.cpp
  ../components/radio_api/src/crystal_job_proposal.cpp
  ../components/radio_api/src/crystal_job_adapter.cpp)
target_include_directories(radio_api PUBLIC
  ../components/radio_api/include)
target_link_libraries(radio_api PUBLIC radio_core net_api)

add_executable(port_failure_map_tests radio_api/port_failure_map_tests.cpp)
target_link_libraries(port_failure_map_tests PRIVATE radio_api
  GTest::gtest_main)
add_test(NAME port_failure_map_tests COMMAND port_failure_map_tests)

add_executable(tuner_view_map_tests radio_api/tuner_view_map_tests.cpp)
target_link_libraries(tuner_view_map_tests PRIVATE radio_api
  GTest::gtest_main)
add_test(NAME tuner_view_map_tests COMMAND tuner_view_map_tests)

add_executable(tuner_control_adapter_tests
  radio_api/tuner_control_adapter_tests.cpp)
target_include_directories(tuner_control_adapter_tests PRIVATE radio_core)
target_link_libraries(tuner_control_adapter_tests PRIVATE radio_api
  GTest::gtest_main)
add_test(NAME tuner_control_adapter_tests
  COMMAND tuner_control_adapter_tests)
add_executable(tuner_play_stack_tests radio_api/tuner_play_stack_tests.cpp)
target_include_directories(tuner_play_stack_tests PRIVATE radio_core)
target_link_libraries(tuner_play_stack_tests PRIVATE radio_api
  GTest::gtest_main Threads::Threads)
add_test(NAME tuner_play_stack_tests COMMAND tuner_play_stack_tests)

# 7.B.7: pairing and A2DP of the module, and the Bluetooth commands.
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_link_features.cpp)
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_remote_cells.cpp
  ../components/bt1058/src/bt_endpoints.cpp)
target_sources(boot_core PRIVATE
  ../components/boot_core/src/unserved_endpoint.cpp)
target_sources(boot_shell_logic PRIVATE
  ../components/boot_shell/src/bt_routes.cpp)

add_executable(bt_command_tests bt1058/bt_command_tests.cpp)
target_include_directories(bt_command_tests PRIVATE bt1058)
target_link_libraries(bt_command_tests PRIVATE bt1058 ble_maint
  GTest::gtest_main)
add_test(NAME bt_command_tests COMMAND bt_command_tests)

# 7.B.8a: BT1058 pins and analog view over the platform HAL.
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_gpio_pins.cpp
  ../components/bt1058/src/gate_analog_view.cpp)

add_executable(bt_adapter_tests bt1058/bt_adapter_tests.cpp)
target_include_directories(bt_adapter_tests PRIVATE bt1058 platform_core)
target_link_libraries(bt_adapter_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_adapter_tests COMMAND bt_adapter_tests)

# 7.B.17: UART lines of the BT1058, connected only with the rail on.
target_sources(platform_core PRIVATE
  ../components/platform_core/src/uart_lines.cpp)
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_serial_hookup.cpp)

add_executable(uart_lines_tests platform_core/uart_lines_tests.cpp)
target_link_libraries(uart_lines_tests PRIVATE platform_core GTest::gtest_main)
add_test(NAME uart_lines_tests COMMAND uart_lines_tests)

# Explicit command for the analog domain.
add_executable(analog_control_tests power_core/analog_control_tests.cpp)
target_include_directories(analog_control_tests PRIVATE platform_core)
target_link_libraries(analog_control_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME analog_control_tests COMMAND analog_control_tests)

# The link seam that pauses a task just before it takes the lock of the gate.
add_executable(analog_control_lock_tests
  power_core/analog_control_lock_tests.cpp)
target_include_directories(analog_control_lock_tests PRIVATE platform_core)
target_link_libraries(analog_control_lock_tests PRIVATE power_core
  GTest::gtest_main)
target_link_options(analog_control_lock_tests PRIVATE
  -Wl,--wrap=pthread_mutex_lock)
add_test(NAME analog_control_lock_tests COMMAND analog_control_lock_tests)

add_executable(command_dispatcher_tests commands/command_dispatcher_tests.cpp)
target_include_directories(command_dispatcher_tests PRIVATE platform_core
  power_core)
target_link_libraries(command_dispatcher_tests PRIVATE commands
  GTest::gtest_main)
add_test(NAME command_dispatcher_tests COMMAND command_dispatcher_tests)

# Automatic power-on of the analog domain.
add_executable(analog_auto_policy_tests
  power_core/analog_auto_policy_tests.cpp)
target_include_directories(analog_auto_policy_tests PRIVATE platform_core)
target_link_libraries(analog_auto_policy_tests PRIVATE commands
  GTest::gtest_main)
add_test(NAME analog_auto_policy_tests COMMAND analog_auto_policy_tests)

add_library(power_shell_logic
  ../components/power_shell/src/nvs_analog_preference.cpp
  ../components/power_shell/src/nvs_battery_fitment.cpp
  ../components/power_shell/src/nvs_full_charge.cpp)
target_include_directories(power_shell_logic PUBLIC
  ../components/power_shell/include)
target_link_libraries(power_shell_logic PUBLIC power_core boot_shell_logic)

add_executable(nvs_analog_preference_tests
  power_shell/nvs_analog_preference_tests.cpp)
target_include_directories(nvs_analog_preference_tests PRIVATE platform_core
  boot_shell)
target_link_libraries(nvs_analog_preference_tests PRIVATE power_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_analog_preference_tests
  COMMAND nvs_analog_preference_tests)

add_executable(nvs_battery_fitment_tests
  power_shell/nvs_battery_fitment_tests.cpp)
target_include_directories(nvs_battery_fitment_tests PRIVATE platform_core
  boot_shell power_core)
target_link_libraries(nvs_battery_fitment_tests PRIVATE power_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_battery_fitment_tests
  COMMAND nvs_battery_fitment_tests)

add_executable(network_stack_tests boot_shell/network_stack_tests.cpp)
target_link_libraries(network_stack_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME network_stack_tests COMMAND network_stack_tests)

# ---- audio_shell (chapter 8.4) ----
add_library(aio_shell_logic ../components/audio_shell/src/esp_i2s_link.cpp)
target_include_directories(aio_shell_logic PUBLIC
  ../components/audio_shell/include)
target_link_libraries(aio_shell_logic PUBLIC aio_lib)

add_executable(esp_i2s_error_tests audio_shell/esp_i2s_error_tests.cpp)
target_link_libraries(esp_i2s_error_tests PRIVATE aio_shell_logic
  GTest::gtest_main)
add_test(NAME esp_i2s_error_tests COMMAND esp_i2s_error_tests)

add_executable(esp_i2s_link_tests audio_shell/esp_i2s_link_tests.cpp)
target_link_libraries(esp_i2s_link_tests PRIVATE aio_shell_logic
  GTest::gtest_main)
add_test(NAME esp_i2s_link_tests COMMAND esp_i2s_link_tests)

add_executable(esp_i2s_link_io_tests audio_shell/esp_i2s_link_io_tests.cpp)
target_link_libraries(esp_i2s_link_io_tests PRIVATE aio_shell_logic
  GTest::gtest_main)
add_test(NAME esp_i2s_link_io_tests COMMAND esp_i2s_link_io_tests)
# ---- diag_core and diag_api (step G2) ----
add_library(diag_core
  ../components/diag_core/src/diag_check.cpp
  ../components/diag_core/src/diag_registry.cpp
  ../components/diag_core/src/self_test_with_peripherals.cpp
  ../components/diag_core/src/reading_cell.cpp
  ../components/diag_core/src/expected_checks.cpp)
target_include_directories(diag_core PUBLIC ../components/diag_core/include)
target_link_libraries(diag_core PUBLIC platform_core boot_core power_core)

add_library(diag_api
  ../components/diag_api/src/peripheral_checks.cpp
  ../components/diag_api/src/boot_checks.cpp
  ../components/diag_api/src/board_trial_progress.cpp)
target_include_directories(diag_api PUBLIC ../components/diag_api/include)
target_link_libraries(diag_api PUBLIC diag_core net_api)

add_executable(diag_checks_tests diag_core/diag_checks_tests.cpp)
target_link_libraries(diag_checks_tests PRIVATE diag_core GTest::gtest_main)
add_test(NAME diag_checks_tests COMMAND diag_checks_tests)

add_executable(diag_registry_tests diag_core/diag_registry_tests.cpp)
target_link_libraries(diag_registry_tests PRIVATE diag_core GTest::gtest_main)
add_test(NAME diag_registry_tests COMMAND diag_registry_tests)

add_executable(self_test_with_peripherals_tests
  diag_core/self_test_with_peripherals_tests.cpp)
target_include_directories(self_test_with_peripherals_tests PRIVATE boot_core .)
target_link_libraries(self_test_with_peripherals_tests PRIVATE diag_core
  GTest::gtest_main)
add_test(NAME self_test_with_peripherals_tests
  COMMAND self_test_with_peripherals_tests)

add_executable(peripheral_checks_tests diag_core/peripheral_checks_tests.cpp)
target_link_libraries(peripheral_checks_tests PRIVATE diag_api
  GTest::gtest_main)
add_test(NAME peripheral_checks_tests COMMAND peripheral_checks_tests)

add_executable(board_trial_progress_tests
  diag_core/board_trial_progress_tests.cpp)
target_include_directories(board_trial_progress_tests PRIVATE boot_core)
target_link_libraries(board_trial_progress_tests PRIVATE diag_api
  GTest::gtest_main)
add_test(NAME board_trial_progress_tests COMMAND board_trial_progress_tests)

# The confirm task decides over the runner plus the peripheral checks.
target_include_directories(confirm_task_tests PRIVATE diag_core)
target_link_libraries(confirm_task_tests PRIVATE diag_core)

add_executable(compact_status_tests ble_maint/compact_status_tests.cpp)
target_include_directories(compact_status_tests PRIVATE ble_maint)
target_link_libraries(compact_status_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME compact_status_tests COMMAND compact_status_tests)

# ---- dsp_ports: adapters of the DSP task ----
add_library(dsp_ports
  ../components/dsp_ports/src/active_sound_store.cpp
  ../components/dsp_ports/src/audio_control_adapter.cpp
  ../components/dsp_ports/src/bridge_health_section.cpp
  ../components/dsp_ports/src/command_call.cpp
  ../components/dsp_ports/src/dsp_diag_check.cpp
  ../components/dsp_ports/src/dsp_sound.cpp
  ../components/dsp_ports/src/dsp_words_reading.cpp
  ../components/dsp_ports/src/eq_preset_store.cpp
  ../components/dsp_ports/src/factory_sound.cpp
  ../components/dsp_ports/src/held_errors.cpp
  ../components/dsp_ports/src/level_meters_adapter.cpp
  ../components/dsp_ports/src/mixer_adapter.cpp
  ../components/dsp_ports/src/equalizer_adapter.cpp
  ../components/dsp_ports/src/outputs_adapter.cpp
  ../components/dsp_ports/src/scene_mixer_adapter.cpp
  ../components/dsp_ports/src/selectable_inputs.cpp
  ../components/dsp_ports/src/sound_desk_call.cpp
  ../components/dsp_ports/src/active_sound_keeper.cpp
  ../components/dsp_ports/src/dsp_health_section.cpp
  ../components/dsp_ports/src/stored_sound.cpp
  ../components/dsp_ports/src/mute_adapter.cpp
  ../components/dsp_ports/src/ota_update_activity.cpp
  ../components/dsp_ports/src/profile_mapping.cpp
  ../components/dsp_ports/src/radio_quiet_gate.cpp
  ../components/dsp_ports/src/routed_source_adapter.cpp
  ../components/dsp_ports/src/sound_hold_adapter.cpp
  ../components/dsp_ports/src/sound_profile_sink_adapter.cpp
  ../components/dsp_ports/src/source_route_adapter.cpp
  ../components/dsp_ports/src/source_sound_mapping.cpp
  ../components/dsp_ports/src/stored_profile_adapter.cpp
  ../components/dsp_ports/src/u14_control_adapter.cpp
  ../components/dsp_ports/src/volume_adapter.cpp)
target_include_directories(dsp_ports PUBLIC ../components/dsp_ports/include)
target_link_libraries(dsp_ports PUBLIC core dsp_core svc_source
  svc_profiles svc_playback net_api diag_core)

add_executable(dsp_ports_tests
  dsp_ports/audio_control_adapter_tests.cpp
  dsp_ports/sound_held_tests.cpp
  dsp_ports/bridge_health_section_tests.cpp
  dsp_ports/command_call_tests.cpp
  dsp_ports/crossfade_timing_tests.cpp
  dsp_ports/command_timing_tests.cpp
  dsp_ports/dsp_diag_check_tests.cpp
  dsp_ports/dsp_health_section_tests.cpp
  dsp_ports/dsp_health_times_tests.cpp
  dsp_ports/dsp_sound_tests.cpp
  dsp_ports/end_to_end_tests.cpp
  dsp_ports/level_meters_adapter_tests.cpp
  dsp_ports/factory_sound_tests.cpp
  dsp_ports/held_errors_tests.cpp
  dsp_ports/profile_mapping_tests.cpp
  dsp_ports/mute_adapter_tests.cpp
  dsp_ports/mixer_adapter_tests.cpp
  dsp_ports/sound_desk_adapter_tests.cpp
  dsp_ports/selectable_inputs_tests.cpp
  dsp_ports/mix_scene_store_tests.cpp
  dsp_ports/active_sound_store_tests.cpp
  dsp_ports/start_withheld_tests.cpp
  dsp_ports/stored_sound_tests.cpp
  dsp_ports/optical_restart_tests.cpp
  dsp_ports/eq_preset_store_tests.cpp
  dsp_ports/ota_update_activity_tests.cpp
  dsp_ports/routed_source_adapter_tests.cpp
  dsp_ports/source_change_wait_tests.cpp
  dsp_ports/source_route_adapter_tests.cpp
  dsp_ports/source_sound_mapping_tests.cpp
  dsp_ports/sound_profile_sink_adapter_tests.cpp
  dsp_ports/stored_profile_adapter_tests.cpp
  dsp_ports/u14_control_adapter_tests.cpp
  dsp_ports/volume_adapter_tests.cpp
  dsp_ports/volume_end_to_end_tests.cpp)
target_include_directories(dsp_ports_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/dsp_core
  ${CMAKE_CURRENT_SOURCE_DIR}/net_api
  ${CMAKE_CURRENT_SOURCE_DIR}/services)
target_compile_definitions(dsp_ports_tests PRIVATE
  DSP_PROGRAM_V5_PATH="${DSP_PROGRAM_V5}"
  DSP_PROGRAM_V6_PATH="${DSP_PROGRAM_V6}"
  SELFBOOT_V5_PATH="${DSP_DATA}/selfboot_v5.bin"
  EEPROM_WRITER_PATH="${DSP_DATA}/eeprom_writer.bin")
target_link_libraries(dsp_ports_tests PRIVATE dsp_ports GTest::gtest_main)
add_test(NAME dsp_ports_tests COMMAND dsp_ports_tests)
# Analog ports of the other chapters, answered from the gate.
add_library(analog_views ../components/analog_views/src/analog_gate_view.cpp)
target_include_directories(analog_views PUBLIC
  ../components/analog_views/include)
target_link_libraries(analog_views PUBLIC platform_core core dsp_core
  svc_source boot_core)

add_executable(analog_gate_view_tests
  analog_views/analog_gate_view_tests.cpp)
target_include_directories(analog_gate_view_tests PRIVATE platform_core)
target_link_libraries(analog_gate_view_tests PRIVATE analog_views
  GTest::gtest_main)
add_test(NAME analog_gate_view_tests COMMAND analog_gate_view_tests)

add_executable(health_sections_tests boot_core/health_sections_tests.cpp)
target_link_libraries(health_sections_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME health_sections_tests COMMAND health_sections_tests)
add_executable(dsp_eeprom_endpoint_tests
  net_api/dsp_eeprom_endpoint_tests.cpp)
target_include_directories(dsp_eeprom_endpoint_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(dsp_eeprom_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME dsp_eeprom_endpoint_tests COMMAND dsp_eeprom_endpoint_tests)

add_executable(health_section_names_tests
  boot_core/health_section_names_tests.cpp)
target_link_libraries(health_section_names_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME health_section_names_tests
  COMMAND health_section_names_tests)

add_executable(recovery_section_tests boot_core/recovery_section_tests.cpp)
target_link_libraries(recovery_section_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME recovery_section_tests COMMAND recovery_section_tests)

add_executable(station_codec_tests net_api/station_codec_tests.cpp)
target_link_libraries(station_codec_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME station_codec_tests COMMAND station_codec_tests)

add_executable(station_reset_endpoint_tests
  net_api/station_reset_endpoint_tests.cpp)
target_link_libraries(station_reset_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME station_reset_endpoint_tests
  COMMAND station_reset_endpoint_tests)

add_executable(station_endpoint_tests net_api/station_endpoint_tests.cpp)
target_link_libraries(station_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME station_endpoint_tests COMMAND station_endpoint_tests)

# ---- radio task (chapter 6.9) ----
add_executable(beating_delay_tests radio_core/beating_delay_tests.cpp)
target_include_directories(beating_delay_tests PRIVATE radio_core)
target_link_libraries(beating_delay_tests PRIVATE radio_core boot_core
  GTest::gtest_main)
add_test(NAME beating_delay_tests COMMAND beating_delay_tests)

add_executable(heartbeat_alive_tests radio_shell/heartbeat_alive_tests.cpp)
target_link_libraries(heartbeat_alive_tests PRIVATE radio_shell_logic
  GTest::gtest_main)
add_test(NAME heartbeat_alive_tests COMMAND heartbeat_alive_tests)

add_executable(radio_mailbox_tests radio_shell/radio_mailbox_tests.cpp)
target_include_directories(radio_mailbox_tests PRIVATE radio_core)
target_link_libraries(radio_mailbox_tests PRIVATE radio_shell_logic
  GTest::gtest_main Threads::Threads)
add_test(NAME radio_mailbox_tests COMMAND radio_mailbox_tests)

add_executable(radio_mailbox_race_tests
  radio_shell/radio_mailbox_race_tests.cpp)
target_link_libraries(radio_mailbox_race_tests PRIVATE radio_shell_logic
  GTest::gtest_main Threads::Threads)
add_test(NAME radio_mailbox_race_tests COMMAND radio_mailbox_race_tests)

add_executable(service_list_box_tests radio_core/service_list_box_tests.cpp)
target_link_libraries(service_list_box_tests PRIVATE radio_core
  GTest::gtest_main Threads::Threads)
add_test(NAME service_list_box_tests COMMAND service_list_box_tests)

add_executable(radio_task_tests radio_shell/radio_task_tests.cpp)
target_include_directories(radio_task_tests PRIVATE radio_core)
target_link_libraries(radio_task_tests PRIVATE radio_shell_logic
  GTest::gtest_main Threads::Threads)
add_test(NAME radio_task_tests COMMAND radio_task_tests)

add_executable(radio_task_list_tests radio_shell/radio_task_list_tests.cpp)
target_include_directories(radio_task_list_tests PRIVATE radio_core)
target_link_libraries(radio_task_list_tests PRIVATE radio_shell_logic
  GTest::gtest_main Threads::Threads)
add_test(NAME radio_task_list_tests COMMAND radio_task_list_tests)

add_executable(radio_task_stack_tests radio_shell/radio_task_stack_tests.cpp)
target_include_directories(radio_task_stack_tests PRIVATE radio_core)
target_link_libraries(radio_task_stack_tests PRIVATE radio_shell_logic
  GTest::gtest_main Threads::Threads)
add_test(NAME radio_task_stack_tests COMMAND radio_task_stack_tests)

# ---- legacy station migration (10.8-P1) -------------------------------
add_library(svc_migration
  ../components/services/src/legacy_text.cpp
  ../components/services/src/legacy_station_json.cpp
  ../components/services/src/legacy_stations_codec.cpp
  ../components/services/src/legacy_station_reader.cpp
  ../components/services/src/legacy_list_split.cpp
  ../components/services/src/station_migration.cpp
  ../components/services/src/utf8_text.cpp)
target_include_directories(svc_migration PUBLIC ../components/services/include)
target_link_libraries(svc_migration PUBLIC svc_stations)

add_executable(utf8_text_tests services/utf8_text_tests.cpp)
target_link_libraries(utf8_text_tests PRIVATE svc_migration GTest::gtest_main)
add_test(NAME utf8_text_tests COMMAND utf8_text_tests)

add_executable(legacy_text_tests services/legacy_text_tests.cpp)
target_link_libraries(legacy_text_tests PRIVATE svc_migration GTest::gtest_main)
add_test(NAME legacy_text_tests COMMAND legacy_text_tests)

add_executable(legacy_station_json_tests services/legacy_station_json_tests.cpp)
target_link_libraries(legacy_station_json_tests PRIVATE svc_migration GTest::gtest_main)
add_test(NAME legacy_station_json_tests COMMAND legacy_station_json_tests)

add_executable(legacy_stations_codec_tests services/legacy_stations_codec_tests.cpp)
target_link_libraries(legacy_stations_codec_tests PRIVATE svc_migration GTest::gtest_main)
add_test(NAME legacy_stations_codec_tests COMMAND legacy_stations_codec_tests)

add_executable(station_migration_tests services/station_migration_tests.cpp)
target_link_libraries(station_migration_tests PRIVATE svc_migration GTest::gtest_main)
add_test(NAME station_migration_tests COMMAND station_migration_tests)

add_library(svc_migration_shell
  ../components/services_shell/src/nvs_legacy_stations.cpp
  ../components/services_shell/src/station_reloader.cpp)
target_include_directories(svc_migration_shell PUBLIC
  ../components/services_shell/include)
target_link_libraries(svc_migration_shell PUBLIC svc_migration core
  boot_shell_logic)

add_executable(nvs_legacy_stations_tests
  services_shell/nvs_legacy_stations_tests.cpp)
target_include_directories(nvs_legacy_stations_tests PRIVATE services)
target_link_libraries(nvs_legacy_stations_tests PRIVATE svc_migration_shell
  boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_legacy_stations_tests COMMAND nvs_legacy_stations_tests)

add_executable(station_reloader_tests
  services_shell/station_reloader_tests.cpp)
target_link_libraries(station_reloader_tests PRIVATE svc_migration_shell
  GTest::gtest_main)
add_test(NAME station_reloader_tests COMMAND station_reloader_tests)
foreach(app_contract request response)
  set(app_test app_${app_contract}_contract_tests)
  add_executable(${app_test} net_api/${app_test}.cpp)
  target_link_libraries(${app_test} PRIVATE net_api GTest::gtest_main)
  add_test(NAME ${app_test} COMMAND ${app_test})
endforeach()
add_executable(station_recall_tests net_api/station_recall_tests.cpp)
target_link_libraries(station_recall_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME station_recall_tests COMMAND station_recall_tests)

add_executable(station_recaller_tests net_api/station_recaller_tests.cpp)
target_link_libraries(station_recaller_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME station_recaller_tests COMMAND station_recaller_tests)

add_executable(station_tune_endpoint_tests
  net_api/station_tune_endpoint_tests.cpp)
target_link_libraries(station_tune_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME station_tune_endpoint_tests COMMAND station_tune_endpoint_tests)

# ---- sigma_shell: sockets of the SigmaStudio+ bridge ----
add_library(sigma_shell
  ../components/sigma_shell/src/lwip_sigma_connection.cpp
  ../components/sigma_shell/src/lwip_sigma_listener.cpp
  ../components/sigma_shell/src/sigma_task.cpp
  ../components/sigma_shell/src/socket_handle.cpp)
target_include_directories(sigma_shell PUBLIC
  ../components/sigma_shell/include
  ../components/boot_shell/include)
target_link_libraries(sigma_shell PUBLIC dsp_core)

add_executable(sigma_shell_tests
  sigma_shell/sigma_socket_tests.cpp
  sigma_shell/sigma_task_tests.cpp)
target_include_directories(sigma_shell_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/dsp_core)
target_link_libraries(sigma_shell_tests PRIVATE sigma_shell boot_shell_fakes
  GTest::gtest_main)
add_test(NAME sigma_shell_tests COMMAND sigma_shell_tests)

# ---- radio composition (chapter 6.9) ----
add_executable(analog_pin_bank_tests platform_core/analog_pin_bank_tests.cpp)
target_link_libraries(analog_pin_bank_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME analog_pin_bank_tests COMMAND analog_pin_bank_tests)

add_executable(smode_reset_pin_tests radio_core/smode_reset_pin_tests.cpp)
target_link_libraries(smode_reset_pin_tests PRIVATE radio_core platform_core
  GTest::gtest_main)
add_test(NAME smode_reset_pin_tests COMMAND smode_reset_pin_tests)

add_executable(chosen_images_tests radio_core/chosen_images_tests.cpp)
target_include_directories(chosen_images_tests PRIVATE radio_core)
target_link_libraries(chosen_images_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME chosen_images_tests COMMAND chosen_images_tests)

add_executable(store_images_tests radio_core/store_images_tests.cpp)
target_include_directories(store_images_tests PRIVATE radio_core)
target_link_libraries(store_images_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME store_images_tests COMMAND store_images_tests)

add_executable(radio_health_bridge_tests
  radio_health/radio_health_bridge_tests.cpp)
target_include_directories(radio_health_bridge_tests PRIVATE radio_core)
target_link_libraries(radio_health_bridge_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME radio_health_bridge_tests COMMAND radio_health_bridge_tests)

foreach(radio_piece radio_stack)
  add_executable(${radio_piece}_tests radio_shell/${radio_piece}_tests.cpp)
  target_include_directories(${radio_piece}_tests PRIVATE radio_core
    platform_core boot_shell)
  target_link_libraries(${radio_piece}_tests PRIVATE radio_shell_logic
    boot_shell_fakes GTest::gtest_main Threads::Threads)
  add_test(NAME ${radio_piece}_tests COMMAND ${radio_piece}_tests)
endforeach()

# ---- crystal calibration (chapter 6.8) ----
add_executable(xtal_record_tests radio_core/xtal_record_tests.cpp)
target_link_libraries(xtal_record_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME xtal_record_tests COMMAND xtal_record_tests)
add_executable(crystal_resolver_tests
  radio_core/crystal_resolver_tests.cpp)
target_link_libraries(crystal_resolver_tests
  PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_resolver_tests COMMAND crystal_resolver_tests)
add_executable(nvs_af_settings_store_tests
  radio_shell/nvs_af_settings_store_tests.cpp)
target_include_directories(nvs_af_settings_store_tests PRIVATE radio_core
  boot_shell platform_core)
target_link_libraries(nvs_af_settings_store_tests
  PRIVATE radio_shell_logic boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_af_settings_store_tests
  COMMAND nvs_af_settings_store_tests)
add_executable(nvs_varactor_store_tests
  radio_shell/nvs_varactor_store_tests.cpp)
target_include_directories(nvs_varactor_store_tests PRIVATE radio_core
  boot_shell platform_core)
target_link_libraries(nvs_varactor_store_tests
  PRIVATE radio_shell_logic boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_varactor_store_tests COMMAND nvs_varactor_store_tests)
add_executable(nvs_antenna_store_tests
  radio_shell/nvs_antenna_store_tests.cpp)
target_include_directories(nvs_antenna_store_tests PRIVATE radio_core
  boot_shell platform_core)
target_link_libraries(nvs_antenna_store_tests
  PRIVATE radio_shell_logic boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_antenna_store_tests COMMAND nvs_antenna_store_tests)
add_executable(crystal_adapters_tests
  radio_shell/crystal_adapters_tests.cpp)
target_include_directories(crystal_adapters_tests PRIVATE radio_core
  boot_shell storage_core platform_core)
target_link_libraries(crystal_adapters_tests
  PRIVATE radio_shell_logic boot_shell_fakes GTest::gtest_main)
add_test(NAME crystal_adapters_tests COMMAND crystal_adapters_tests)
add_executable(xtal_member_tests radio_health/xtal_member_tests.cpp)
target_include_directories(xtal_member_tests PRIVATE radio_core)
target_link_libraries(xtal_member_tests
  PRIVATE radio_health GTest::gtest_main)
add_test(NAME xtal_member_tests COMMAND xtal_member_tests)

add_executable(xtal_diag_tests radio_api/xtal_diag_tests.cpp)
target_include_directories(xtal_diag_tests PRIVATE radio_core)
target_link_libraries(xtal_diag_tests PRIVATE radio_api GTest::gtest_main)
add_test(NAME xtal_diag_tests COMMAND xtal_diag_tests)
add_executable(crystal_math_tests radio_core/crystal_math_tests.cpp)
target_link_libraries(crystal_math_tests
  PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_math_tests COMMAND crystal_math_tests)
add_executable(crystal_measure_tests radio_core/crystal_measure_tests.cpp)
target_include_directories(crystal_measure_tests PRIVATE radio_core)
target_link_libraries(crystal_measure_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_measure_tests COMMAND crystal_measure_tests)
add_executable(crystal_job_tests radio_core/crystal_job_tests.cpp)
target_include_directories(crystal_job_tests PRIVATE radio_core)
target_link_libraries(crystal_job_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_job_tests COMMAND crystal_job_tests)
add_executable(crystal_factory_tests radio_core/crystal_factory_tests.cpp)
target_include_directories(crystal_factory_tests PRIVATE radio_core)
target_link_libraries(crystal_factory_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_factory_tests COMMAND crystal_factory_tests)
add_executable(crystal_trim_tests radio_core/crystal_trim_tests.cpp)
target_include_directories(crystal_trim_tests PRIVATE radio_core)
target_link_libraries(crystal_trim_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_trim_tests COMMAND crystal_trim_tests)
add_executable(crystal_search_tests radio_core/crystal_search_tests.cpp)
target_include_directories(crystal_search_tests PRIVATE radio_core)
target_link_libraries(crystal_search_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_search_tests COMMAND crystal_search_tests)
add_executable(crystal_apply_tests radio_core/crystal_apply_tests.cpp)
target_include_directories(crystal_apply_tests PRIVATE radio_core)
target_link_libraries(crystal_apply_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME crystal_apply_tests COMMAND crystal_apply_tests)
add_executable(calibration_control_adapter_tests
  radio_api/calibration_control_adapter_tests.cpp)
target_link_libraries(calibration_control_adapter_tests
  PRIVATE radio_api GTest::gtest_main)
add_test(NAME calibration_control_adapter_tests
  COMMAND calibration_control_adapter_tests)
add_executable(signal_meter_adapter_tests
  radio_api/signal_meter_adapter_tests.cpp)
target_include_directories(signal_meter_adapter_tests PRIVATE radio_core)
target_link_libraries(signal_meter_adapter_tests
  PRIVATE radio_api GTest::gtest_main)
add_test(NAME signal_meter_adapter_tests
  COMMAND signal_meter_adapter_tests)
add_executable(slide_store_adapter_tests
  radio_api/slide_store_adapter_tests.cpp)
target_link_libraries(slide_store_adapter_tests
  PRIVATE radio_api GTest::gtest_main)
add_test(NAME slide_store_adapter_tests
  COMMAND slide_store_adapter_tests)
add_executable(calibration_confirmation_tests
  radio_api/calibration_confirmation_tests.cpp)
target_include_directories(calibration_confirmation_tests PRIVATE radio_core)
target_link_libraries(calibration_confirmation_tests
  PRIVATE radio_api GTest::gtest_main)
add_test(NAME calibration_confirmation_tests
  COMMAND calibration_confirmation_tests)

# ---- composition of the services (10.9) -------------------------------
add_library(compose_lib
  ../components/services_shell/src/locked_playback_memory.cpp
  ../components/services_compose/src/station_load_watch.cpp
  ../components/services_compose/src/services_boot.cpp
  ../components/services_compose/src/analog_cycle_view.cpp
  ../components/services_compose/src/chosen_volume_view.cpp
  ../components/services_compose/src/selector_resume.cpp
  ../components/services_compose/src/standby_ledger.cpp
  ../components/services_compose/src/playback_write_job.cpp
  ../components/services_compose/src/resume_job.cpp
  ../components/services_compose/src/source_sync_job.cpp
  ../components/services_compose/src/stations_health.cpp
  ../components/services_compose/src/playback_health.cpp
  ../components/services_compose/src/source_health.cpp
  ../components/services_compose/src/monotonic_millis_clock.cpp)
target_include_directories(compose_lib PUBLIC
  ../components/services_compose/include)
target_link_libraries(compose_lib PUBLIC svc_migration_shell svc_playback
  svc_source boot_core)

foreach(compose_test services_boot station_load_watch
    listening_adapters services_jobs health_parts monotonic_millis_clock)
  add_executable(${compose_test}_tests
    services_compose/${compose_test}_tests.cpp)
  target_include_directories(${compose_test}_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(${compose_test}_tests PRIVATE compose_lib
    GTest::gtest_main)
  add_test(NAME ${compose_test}_tests COMMAND ${compose_test}_tests)
endforeach()
add_executable(bt_health_section_tests boot_core/bt_health_section_tests.cpp)
target_link_libraries(bt_health_section_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME bt_health_section_tests COMMAND bt_health_section_tests)

# 7.B.13: periodic query of the A2DP state of the BT1058.
add_executable(bt_a2dp_poll_tests bt1058/bt_a2dp_poll_tests.cpp)
target_include_directories(bt_a2dp_poll_tests PRIVATE bt1058)
target_link_libraries(bt_a2dp_poll_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_a2dp_poll_tests COMMAND bt_a2dp_poll_tests)
target_link_libraries(bt_service_tests PRIVATE composition)

add_executable(bt_pair_flow_tests bt1058/bt_pair_flow_tests.cpp)
target_include_directories(bt_pair_flow_tests PRIVATE bt1058)
target_link_libraries(bt_pair_flow_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_pair_flow_tests COMMAND bt_pair_flow_tests)

# ---- boot_core: grouped health section (10.9-N14) ----
add_executable(group_health_section_tests
  boot_core/group_health_section_tests.cpp)
target_link_libraries(group_health_section_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME group_health_section_tests COMMAND group_health_section_tests)

# ---- boot_core: list of periodic works (10.9-N1) ----
add_executable(periodic_list_tests boot_core/periodic_list_tests.cpp)
target_link_libraries(periodic_list_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME periodic_list_tests COMMAND periodic_list_tests)

add_executable(analog_on_window_tests boot_core/analog_on_window_tests.cpp)
target_link_libraries(analog_on_window_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME analog_on_window_tests COMMAND analog_on_window_tests)

add_executable(consent_endpoint_tests boot_core/consent_endpoint_tests.cpp)
target_link_libraries(consent_endpoint_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME consent_endpoint_tests COMMAND consent_endpoint_tests)

add_executable(confirm_section_tests boot_core/confirm_section_tests.cpp)
target_link_libraries(confirm_section_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME confirm_section_tests COMMAND confirm_section_tests)

add_executable(trial_snapshot_tests boot_core/trial_snapshot_tests.cpp)
target_link_libraries(trial_snapshot_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME trial_snapshot_tests COMMAND trial_snapshot_tests)

# ---- services_shell: station list shared by two tasks (10.9) ----
add_executable(locked_station_store_tests
  services_shell/locked_station_store_tests.cpp
  ../components/services_shell/src/locked_station_store.cpp)
target_include_directories(locked_station_store_tests PRIVATE
  ../components/services_shell/include)
target_link_libraries(locked_station_store_tests PRIVATE svc_stations
  GTest::gtest_main)
add_test(NAME locked_station_store_tests COMMAND locked_station_store_tests)
# ---- clock sources and network time (10.10-C, 10.10-N) -----------------
target_sources(svc_clock PRIVATE
  ../components/services/src/sync_policy.cpp
  ../components/services/src/time_sync.cpp)

add_executable(sync_policy_tests services/sync_policy_tests.cpp)
target_link_libraries(sync_policy_tests PRIVATE svc_clock GTest::gtest_main)
add_test(NAME sync_policy_tests COMMAND sync_policy_tests)

add_executable(time_sync_tests services/time_sync_tests.cpp)
target_link_libraries(time_sync_tests PRIVATE svc_clock GTest::gtest_main)
add_test(NAME time_sync_tests COMMAND time_sync_tests)

add_library(svc_clock_shell
  ../components/services_shell/src/sntp_time_source.cpp
  ../components/services_shell/src/sntp_delivery.cpp
  ../components/services_shell/src/ntp_server_name.cpp
  ../components/services_shell/src/sntp_settings.cpp
  ../components/services_shell/src/clock_health_part.cpp
  ../components/services_shell/src/dab_time_source.cpp
  ../components/services_shell/src/clock_periodic.cpp)
target_include_directories(svc_clock_shell PUBLIC
  ../components/services_shell/include)
target_link_libraries(svc_clock_shell PUBLIC svc_clock boot_core radio_core)

add_executable(sntp_time_source_tests
  services_shell/sntp_time_source_tests.cpp)
target_link_libraries(sntp_time_source_tests PRIVATE svc_clock_shell
  GTest::gtest_main)
add_test(NAME sntp_time_source_tests COMMAND sntp_time_source_tests)

add_executable(sntp_delivery_tests services_shell/sntp_delivery_tests.cpp)
target_link_libraries(sntp_delivery_tests PRIVATE svc_clock_shell
  GTest::gtest_main)
add_test(NAME sntp_delivery_tests COMMAND sntp_delivery_tests)

add_executable(clock_health_part_tests
  services_shell/clock_health_part_tests.cpp)
target_link_libraries(clock_health_part_tests PRIVATE svc_clock_shell
  GTest::gtest_main)
add_test(NAME clock_health_part_tests COMMAND clock_health_part_tests)

add_executable(dab_time_source_tests services_shell/dab_time_source_tests.cpp)
target_link_libraries(dab_time_source_tests PRIVATE svc_clock_shell
  GTest::gtest_main)
add_test(NAME dab_time_source_tests COMMAND dab_time_source_tests)

add_executable(ntp_server_name_tests
  services_shell/ntp_server_name_tests.cpp)
target_link_libraries(ntp_server_name_tests PRIVATE svc_clock_shell
  GTest::gtest_main)
add_test(NAME ntp_server_name_tests COMMAND ntp_server_name_tests)

add_executable(sntp_settings_tests services_shell/sntp_settings_tests.cpp)
target_link_libraries(sntp_settings_tests PRIVATE svc_clock_shell
  GTest::gtest_main)
add_test(NAME sntp_settings_tests COMMAND sntp_settings_tests)

add_executable(clock_periodic_tests services_shell/clock_periodic_tests.cpp)
target_link_libraries(clock_periodic_tests PRIVATE svc_clock_shell
  GTest::gtest_main)
add_test(NAME clock_periodic_tests COMMAND clock_periodic_tests)
# ---- sound profiles (10.14) -------------------------------------------
add_executable(sound_profile_tests core/sound_profile_tests.cpp)
target_link_libraries(sound_profile_tests PRIVATE core GTest::gtest_main)
add_test(NAME sound_profile_tests COMMAND sound_profile_tests)

add_library(svc_profiles
  ../components/services/src/profiled_source.cpp
  ../components/services/src/profile_set.cpp
  ../components/services/src/profile_codec.cpp
  ../components/services/src/profile_book.cpp
  ../components/services/src/profile_applier.cpp
  ../components/services/src/profile_patch.cpp
  ../components/services/src/profile_editing.cpp)
target_include_directories(svc_profiles PUBLIC ../components/services/include)
target_link_libraries(svc_profiles PUBLIC core)

add_executable(profile_codec_tests services/profile_codec_tests.cpp)
target_link_libraries(profile_codec_tests PRIVATE svc_profiles
  GTest::gtest_main)
add_test(NAME profile_codec_tests COMMAND profile_codec_tests)

add_executable(profile_book_tests services/profile_book_tests.cpp)
target_link_libraries(profile_book_tests PRIVATE svc_profiles
  GTest::gtest_main)
add_test(NAME profile_book_tests COMMAND profile_book_tests)

add_executable(source_profile_tests services/source_profile_tests.cpp)
target_link_libraries(source_profile_tests PRIVATE svc_source
  GTest::gtest_main)
add_test(NAME source_profile_tests COMMAND source_profile_tests)

add_executable(profile_applier_tests services/profile_applier_tests.cpp)
target_link_libraries(profile_applier_tests PRIVATE svc_profiles svc_source
  GTest::gtest_main)
add_test(NAME profile_applier_tests COMMAND profile_applier_tests)

add_executable(profile_editing_tests services/profile_editing_tests.cpp)
target_link_libraries(profile_editing_tests PRIVATE svc_profiles svc_source
  GTest::gtest_main)
add_test(NAME profile_editing_tests COMMAND profile_editing_tests)

add_executable(profile_shell_tests
  services_shell/profile_shell_tests.cpp
  ../components/services_shell/src/profile_ticker.cpp
  ../components/services_shell/src/profile_health_section.cpp)
target_include_directories(profile_shell_tests PRIVATE
  ../components/services_shell/include services)
target_link_libraries(profile_shell_tests PRIVATE svc_profiles svc_source
  boot_core GTest::gtest_main)
add_test(NAME profile_shell_tests COMMAND profile_shell_tests)
add_library(diag_board
  ../components/diag_board/src/analog_gate_check.cpp
  ../components/diag_board/src/battery_check.cpp
  ../components/diag_board/src/charger_observers.cpp
  ../components/diag_board/src/bus_error_detail.cpp
  ../components/diag_board/src/hex_reading.cpp
  ../components/diag_board/src/charger_check.cpp
  ../components/diag_board/src/gauge_check.cpp
  ../components/diag_board/src/flash_u3_check.cpp
  ../components/diag_board/src/eui64_check.cpp
  ../components/diag_board/src/identity_probe.cpp)
target_include_directories(diag_board PUBLIC
  ../components/diag_board/include)
target_link_libraries(diag_board PUBLIC diag_core power_core storage_core)

add_executable(charger_check_tests diag_board/charger_check_tests.cpp)
target_include_directories(charger_check_tests PRIVATE diag_core)
target_link_libraries(charger_check_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME charger_check_tests COMMAND charger_check_tests)

add_executable(unidentified_charger_tests
  diag_board/unidentified_charger_tests.cpp)
target_include_directories(unidentified_charger_tests PRIVATE diag_core
  platform_core power_core)
target_link_libraries(unidentified_charger_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME unidentified_charger_tests COMMAND unidentified_charger_tests)

add_executable(gauge_check_tests diag_board/gauge_check_tests.cpp)
target_include_directories(gauge_check_tests PRIVATE diag_core)
target_link_libraries(gauge_check_tests PRIVATE diag_board GTest::gtest_main)
add_test(NAME gauge_check_tests COMMAND gauge_check_tests)

add_executable(flash_u3_check_tests diag_board/flash_u3_check_tests.cpp)
target_include_directories(flash_u3_check_tests PRIVATE diag_core)
target_link_libraries(flash_u3_check_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME flash_u3_check_tests COMMAND flash_u3_check_tests)

add_executable(eui64_check_tests diag_board/eui64_check_tests.cpp)
target_include_directories(eui64_check_tests PRIVATE diag_core storage_core
  platform_core)
target_link_libraries(eui64_check_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME eui64_check_tests COMMAND eui64_check_tests)

add_executable(identity_probe_tests diag_board/identity_probe_tests.cpp)
target_include_directories(identity_probe_tests PRIVATE diag_core
  storage_core platform_core)
target_link_libraries(identity_probe_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME identity_probe_tests COMMAND identity_probe_tests)

add_executable(reading_cell_tests diag_core/reading_cell_tests.cpp)
target_link_libraries(reading_cell_tests PRIVATE diag_core GTest::gtest_main)
add_test(NAME reading_cell_tests COMMAND reading_cell_tests)

add_executable(analog_gate_check_tests
  diag_board/analog_gate_check_tests.cpp)
target_include_directories(analog_gate_check_tests PRIVATE diag_core)
target_link_libraries(analog_gate_check_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME analog_gate_check_tests COMMAND analog_gate_check_tests)

add_executable(expected_checks_tests diag_core/expected_checks_tests.cpp)
target_link_libraries(expected_checks_tests PRIVATE diag_api
  GTest::gtest_main)
add_test(NAME expected_checks_tests COMMAND expected_checks_tests)

add_executable(battery_check_tests diag_board/battery_check_tests.cpp)
target_include_directories(battery_check_tests PRIVATE diag_core)
target_link_libraries(battery_check_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME battery_check_tests COMMAND battery_check_tests)

# ---- composition (stage 1 of main) ----
add_library(composition
  ../components/composition/src/app_identity_cache.cpp)
target_include_directories(composition PUBLIC ../components/composition/include)
target_link_libraries(composition PUBLIC boot_core)

add_executable(app_identity_cache_tests composition/app_identity_cache_tests.cpp)
target_link_libraries(app_identity_cache_tests PRIVATE composition GTest::gtest_main)
add_test(NAME app_identity_cache_tests COMMAND app_identity_cache_tests)

add_executable(safe_copy_race_tests composition/safe_copy_race_tests.cpp)
target_link_libraries(safe_copy_race_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME safe_copy_race_tests COMMAND safe_copy_race_tests)
target_sources(composition PRIVATE
  ../components/composition/src/late_i2c_bus.cpp
  ../components/composition/src/platform_steps.cpp
  ../components/composition/src/step_check.cpp)
target_link_libraries(composition PUBLIC diag_core platform_core power_core
  storage_core)

add_executable(step_check_tests composition/step_check_tests.cpp)
target_link_libraries(step_check_tests PRIVATE composition GTest::gtest_main)
add_test(NAME step_check_tests COMMAND step_check_tests)

add_executable(late_i2c_bus_tests composition/late_i2c_bus_tests.cpp)
target_include_directories(late_i2c_bus_tests PRIVATE storage_core)
target_link_libraries(late_i2c_bus_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME late_i2c_bus_tests COMMAND late_i2c_bus_tests)

add_executable(platform_steps_tests composition/platform_steps_tests.cpp)
target_include_directories(platform_steps_tests PRIVATE storage_core diag_core
  platform_core)
target_link_libraries(platform_steps_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME platform_steps_tests COMMAND platform_steps_tests)

target_sources(composition PRIVATE
  ../components/composition/src/late_analog_control.cpp)

add_executable(late_analog_control_tests
  composition/late_analog_control_tests.cpp)
target_include_directories(late_analog_control_tests PRIVATE power_core
  platform_core)
target_link_libraries(late_analog_control_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME late_analog_control_tests COMMAND late_analog_control_tests)

target_sources(composition PRIVATE
  ../components/composition/src/power_side.cpp
  ../components/composition/src/battery_cutoff.cpp
  ../components/composition/src/late_restart_quiet.cpp)
target_include_directories(composition PUBLIC ../components/services/include)

add_executable(late_restart_quiet_tests
  composition/late_restart_quiet_tests.cpp)
target_include_directories(late_restart_quiet_tests PRIVATE power_core
  platform_core)
target_link_libraries(late_restart_quiet_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME late_restart_quiet_tests COMMAND late_restart_quiet_tests)

target_link_libraries(composition PUBLIC commands svc_source)

add_executable(power_side_tests composition/power_side_tests.cpp)
target_include_directories(power_side_tests PRIVATE power_core
  platform_core)
target_link_libraries(power_side_tests PRIVATE composition
  svc_sleep GTest::gtest_main)
add_test(NAME power_side_tests COMMAND power_side_tests)

target_sources(composition PRIVATE
  ../components/composition/src/board_diag_source.cpp
  ../components/composition/src/not_composed_endpoint.cpp
  ../components/composition/src/peripheral_diagnostics.cpp)
target_link_libraries(composition PUBLIC diag_api)

add_executable(peripheral_diagnostics_tests
  composition/peripheral_diagnostics_tests.cpp)
target_include_directories(peripheral_diagnostics_tests PRIVATE diag_core
  boot_core)
target_link_libraries(peripheral_diagnostics_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME peripheral_diagnostics_tests
  COMMAND peripheral_diagnostics_tests)
add_executable(dab_text_tests radio_core/dab_text_tests.cpp)
target_link_libraries(dab_text_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dab_text_tests COMMAND dab_text_tests)

add_executable(service_data_tests radio_core/service_data_tests.cpp)
target_link_libraries(service_data_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME service_data_tests COMMAND service_data_tests)

add_executable(dls_tests radio_core/dls_tests.cpp)
target_link_libraries(dls_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME dls_tests COMMAND dls_tests)

add_executable(radio_service_poll_tests radio_core/radio_service_poll_tests.cpp)
target_link_libraries(radio_service_poll_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME radio_service_poll_tests COMMAND radio_service_poll_tests)

add_executable(radio_activities_tests radio_core/radio_activities_tests.cpp)
target_link_libraries(radio_activities_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME radio_activities_tests COMMAND radio_activities_tests)

add_executable(programme_data_tests radio_core/programme_data_tests.cpp)
find_package(Threads REQUIRED)
target_link_libraries(programme_data_tests PRIVATE radio_core GTest::gtest_main
  Threads::Threads)
add_test(NAME programme_data_tests COMMAND programme_data_tests)

add_executable(broadcast_text_tests radio_core/broadcast_text_tests.cpp)
target_include_directories(broadcast_text_tests PRIVATE radio_core)
target_link_libraries(broadcast_text_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME broadcast_text_tests COMMAND broadcast_text_tests)

add_executable(fm_rds_command_tests radio_core/fm_rds_command_tests.cpp)
target_include_directories(fm_rds_command_tests PRIVATE radio_core)
target_link_libraries(fm_rds_command_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_rds_command_tests COMMAND fm_rds_command_tests)

add_executable(rds_identity_tests radio_core/rds_identity_tests.cpp)
target_include_directories(rds_identity_tests PRIVATE radio_core)
target_link_libraries(rds_identity_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME rds_identity_tests COMMAND rds_identity_tests)

add_executable(ps_assembler_tests radio_core/ps_assembler_tests.cpp)
target_include_directories(ps_assembler_tests PRIVATE radio_core)
target_link_libraries(ps_assembler_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME ps_assembler_tests COMMAND ps_assembler_tests)

add_executable(rt_assembler_tests radio_core/rt_assembler_tests.cpp)
target_include_directories(rt_assembler_tests PRIVATE radio_core)
target_link_libraries(rt_assembler_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME rt_assembler_tests COMMAND rt_assembler_tests)

add_executable(rt_plus_reader_tests radio_core/rt_plus_reader_tests.cpp)
target_include_directories(rt_plus_reader_tests PRIVATE radio_core)
target_link_libraries(rt_plus_reader_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME rt_plus_reader_tests COMMAND rt_plus_reader_tests)

add_executable(af_collector_tests radio_core/af_collector_tests.cpp)
target_include_directories(af_collector_tests PRIVATE radio_core)
target_link_libraries(af_collector_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME af_collector_tests COMMAND af_collector_tests)

add_executable(ct_tracker_tests radio_core/ct_tracker_tests.cpp)
target_include_directories(ct_tracker_tests PRIVATE radio_core)
target_link_libraries(ct_tracker_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME ct_tracker_tests COMMAND ct_tracker_tests)

add_executable(rds_session_tests radio_core/rds_session_tests.cpp)
target_include_directories(rds_session_tests PRIVATE radio_core)
target_link_libraries(rds_session_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME rds_session_tests COMMAND rds_session_tests)

add_executable(fm_receiver_tests radio_core/fm_receiver_tests.cpp)
target_include_directories(fm_receiver_tests PRIVATE radio_core)
target_link_libraries(fm_receiver_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_receiver_tests COMMAND fm_receiver_tests)

add_executable(rds_box_tests radio_core/rds_box_tests.cpp)
target_include_directories(rds_box_tests PRIVATE radio_core)
target_link_libraries(rds_box_tests PRIVATE radio_core
  GTest::gtest_main Threads::Threads)
add_test(NAME rds_box_tests COMMAND rds_box_tests)

add_executable(radio_service_rds_tests radio_core/radio_service_rds_tests.cpp)
target_include_directories(radio_service_rds_tests PRIVATE radio_core)
target_link_libraries(radio_service_rds_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME radio_service_rds_tests COMMAND radio_service_rds_tests)

add_executable(rds_health_section_tests
  radio_health/rds_health_section_tests.cpp)
target_link_libraries(rds_health_section_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME rds_health_section_tests COMMAND rds_health_section_tests)

add_executable(scan_seek_link_tests radio_core/scan_seek_link_tests.cpp)
target_include_directories(scan_seek_link_tests PRIVATE radio_core)
target_link_libraries(scan_seek_link_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME scan_seek_link_tests COMMAND scan_seek_link_tests)

add_executable(scan_box_tests radio_core/scan_box_tests.cpp)
target_include_directories(scan_box_tests PRIVATE radio_core)
target_link_libraries(scan_box_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_box_tests COMMAND scan_box_tests)

add_executable(scan_runner_tests radio_core/scan_runner_tests.cpp)
target_include_directories(scan_runner_tests PRIVATE radio_core)
target_link_libraries(scan_runner_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME scan_runner_tests COMMAND scan_runner_tests)

add_executable(scan_seek_tests radio_core/scan_seek_tests.cpp)
target_include_directories(scan_seek_tests PRIVATE radio_core)
target_link_libraries(scan_seek_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_seek_tests COMMAND scan_seek_tests)

add_executable(scan_seek_skip_tests radio_core/scan_seek_skip_tests.cpp)
target_include_directories(scan_seek_skip_tests PRIVATE radio_core)
target_link_libraries(scan_seek_skip_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_seek_skip_tests COMMAND scan_seek_skip_tests)

add_executable(seek_course_tests radio_core/seek_course_tests.cpp)
target_link_libraries(seek_course_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME seek_course_tests COMMAND seek_course_tests)

add_executable(tune_stamp_box_tests radio_core/tune_stamp_box_tests.cpp)
target_include_directories(tune_stamp_box_tests PRIVATE radio_core)
target_link_libraries(tune_stamp_box_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME tune_stamp_box_tests COMMAND tune_stamp_box_tests)

add_executable(scan_fm_tests radio_core/scan_fm_tests.cpp)
target_include_directories(scan_fm_tests PRIVATE radio_core)
target_link_libraries(scan_fm_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_fm_tests COMMAND scan_fm_tests)

add_executable(scan_fm_failure_tests radio_core/scan_fm_failure_tests.cpp)
target_include_directories(scan_fm_failure_tests PRIVATE radio_core)
target_link_libraries(scan_fm_failure_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_fm_failure_tests COMMAND scan_fm_failure_tests)

add_executable(scan_command_table_tests radio_core/scan_command_table_tests.cpp)
target_include_directories(scan_command_table_tests PRIVATE radio_core)
target_link_libraries(scan_command_table_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_command_table_tests COMMAND scan_command_table_tests)

# K6-K7 of scansione-completa-correzione.md.
add_executable(scan_skips_tests radio_core/scan_skips_tests.cpp)
target_link_libraries(scan_skips_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_skips_tests COMMAND scan_skips_tests)

add_executable(fm_scan_skip_tests radio_core/fm_scan_skip_tests.cpp)
target_include_directories(fm_scan_skip_tests PRIVATE radio_core)
target_link_libraries(fm_scan_skip_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME fm_scan_skip_tests COMMAND fm_scan_skip_tests)

add_executable(scan_takeover_tests radio_core/scan_takeover_tests.cpp)
target_include_directories(scan_takeover_tests PRIVATE radio_core)
target_link_libraries(scan_takeover_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_takeover_tests COMMAND scan_takeover_tests)

add_executable(scan_fm_threshold_tests
  radio_core/scan_fm_threshold_tests.cpp)
target_include_directories(scan_fm_threshold_tests PRIVATE radio_core)
target_link_libraries(scan_fm_threshold_tests
  PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_fm_threshold_tests COMMAND scan_fm_threshold_tests)

add_executable(service_list_settle_tests
  radio_core/service_list_settle_tests.cpp)
target_include_directories(service_list_settle_tests PRIVATE radio_core)
target_link_libraries(service_list_settle_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME service_list_settle_tests COMMAND service_list_settle_tests)

add_executable(scan_dab_list_tests radio_core/scan_dab_list_tests.cpp)
target_include_directories(scan_dab_list_tests PRIVATE radio_core)
target_link_libraries(scan_dab_list_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME scan_dab_list_tests COMMAND scan_dab_list_tests)

add_executable(scan_dab_tests radio_core/scan_dab_tests.cpp)
target_include_directories(scan_dab_tests PRIVATE radio_core)
target_link_libraries(scan_dab_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_dab_tests COMMAND scan_dab_tests)

add_executable(scan_restore_tests radio_core/scan_restore_tests.cpp)
target_include_directories(scan_restore_tests PRIVATE radio_core)
target_link_libraries(scan_restore_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME scan_restore_tests COMMAND scan_restore_tests)

add_executable(varactor_line_tests radio_core/varactor_line_tests.cpp)
target_include_directories(varactor_line_tests PRIVATE radio_core)
target_link_libraries(varactor_line_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME varactor_line_tests COMMAND varactor_line_tests)

add_executable(curve_math_tests radio_core/curve_math_tests.cpp)
target_include_directories(curve_math_tests PRIVATE radio_core)
target_link_libraries(curve_math_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME curve_math_tests COMMAND curve_math_tests)

add_executable(curve_board1_tests radio_core/curve_board1_tests.cpp)
target_include_directories(curve_board1_tests PRIVATE radio_core)
target_link_libraries(curve_board1_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME curve_board1_tests COMMAND curve_board1_tests)

add_executable(test_rssi_tests radio_core/test_rssi_tests.cpp)
target_include_directories(test_rssi_tests PRIVATE radio_core)
target_link_libraries(test_rssi_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME test_rssi_tests COMMAND test_rssi_tests)

add_executable(scan_curve_tests radio_core/scan_curve_tests.cpp)
target_include_directories(scan_curve_tests PRIVATE radio_core)
target_link_libraries(scan_curve_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME scan_curve_tests COMMAND scan_curve_tests)

add_executable(scan_spectrum_tests radio_core/scan_spectrum_tests.cpp)
target_include_directories(scan_spectrum_tests PRIVATE radio_core)
target_link_libraries(scan_spectrum_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME scan_spectrum_tests COMMAND scan_spectrum_tests)

add_executable(scan_adapter_tests radio_api/radio_scan_adapter_tests.cpp)
target_include_directories(scan_adapter_tests PRIVATE radio_api radio_core)
target_link_libraries(scan_adapter_tests PRIVATE radio_api GTest::gtest_main)
add_test(NAME scan_adapter_tests COMMAND scan_adapter_tests)

add_executable(antenna_curve_adapter_tests
  radio_api/antenna_curve_adapter_tests.cpp)
target_include_directories(antenna_curve_adapter_tests
  PRIVATE radio_api radio_core)
target_link_libraries(antenna_curve_adapter_tests
  PRIVATE radio_api GTest::gtest_main)
add_test(NAME antenna_curve_adapter_tests
  COMMAND antenna_curve_adapter_tests)

add_executable(crystal_job_adapter_tests
  radio_api/crystal_job_adapter_tests.cpp)
target_include_directories(crystal_job_adapter_tests
  PRIVATE radio_api radio_core)
target_link_libraries(crystal_job_adapter_tests
  PRIVATE radio_api GTest::gtest_main)
add_test(NAME crystal_job_adapter_tests
  COMMAND crystal_job_adapter_tests)

add_executable(scan_band_fault_views_tests
  radio_api/scan_band_fault_views_tests.cpp)
target_include_directories(scan_band_fault_views_tests
  PRIVATE radio_api radio_core)
target_link_libraries(scan_band_fault_views_tests
  PRIVATE radio_api radio_core GTest::gtest_main)
add_test(NAME scan_band_fault_views_tests
  COMMAND scan_band_fault_views_tests)

add_executable(scan_health_tests radio_health/scan_health_section_tests.cpp)
target_include_directories(scan_health_tests PRIVATE radio_core)
target_link_libraries(scan_health_tests PRIVATE radio_health
  GTest::gtest_main)
add_test(NAME scan_health_tests COMMAND scan_health_tests)

# ---- boot_core: quoting of JSON texts (9.B2) ----
add_executable(json_writer_tests boot_core/json_writer_tests.cpp)
target_link_libraries(json_writer_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME json_writer_tests COMMAND json_writer_tests)

add_executable(scan_codec_tests net_api/scan_codec_tests.cpp)
target_link_libraries(scan_codec_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME scan_codec_tests COMMAND scan_codec_tests)

add_executable(scan_endpoint_tests net_api/scan_endpoint_tests.cpp)
target_link_libraries(scan_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME scan_endpoint_tests COMMAND scan_endpoint_tests)

add_executable(follow_codec_tests net_api/follow_codec_tests.cpp)
target_link_libraries(follow_codec_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME follow_codec_tests COMMAND follow_codec_tests)

add_executable(follow_endpoint_tests net_api/follow_endpoint_tests.cpp)
target_link_libraries(follow_endpoint_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME follow_endpoint_tests COMMAND follow_endpoint_tests)

add_executable(spectrum_tests net_api/spectrum_tests.cpp)
target_link_libraries(spectrum_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME spectrum_tests COMMAND spectrum_tests)

add_executable(slide_route_tests net_shell/slide_route_tests.cpp)
target_include_directories(slide_route_tests PRIVATE net_api boot_shell)
target_link_libraries(slide_route_tests PRIVATE net_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME slide_route_tests COMMAND slide_route_tests)

add_executable(static_page_route_tests
  net_shell/static_page_route_tests.cpp)
target_link_libraries(static_page_route_tests PRIVATE net_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME static_page_route_tests COMMAND static_page_route_tests)

add_executable(switched_page_tests net_shell/switched_page_tests.cpp)
target_link_libraries(switched_page_tests PRIVATE net_shell_logic
  GTest::gtest_main)
add_test(NAME switched_page_tests COMMAND switched_page_tests)

add_executable(antenna_calibration_tests
  net_api/antenna_calibration_tests.cpp)
target_link_libraries(antenna_calibration_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME antenna_calibration_tests COMMAND antenna_calibration_tests)

add_executable(antenna_curve_endpoint_tests net_api/antenna_curve_tests.cpp)
target_include_directories(antenna_curve_endpoint_tests PRIVATE boot_core)
target_link_libraries(antenna_curve_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME antenna_curve_endpoint_tests
  COMMAND antenna_curve_endpoint_tests)

add_executable(crystal_job_endpoint_tests net_api/crystal_job_tests.cpp)
target_include_directories(crystal_job_endpoint_tests PRIVATE boot_core)
target_link_libraries(crystal_job_endpoint_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME crystal_job_endpoint_tests
  COMMAND crystal_job_endpoint_tests)

add_executable(crystal_endpoint_measure_tests net_api/crystal_measure_tests.cpp)
target_link_libraries(crystal_endpoint_measure_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME crystal_endpoint_measure_tests
  COMMAND crystal_endpoint_measure_tests)

add_executable(crystal_endpoint_apply_tests net_api/crystal_apply_tests.cpp)
target_include_directories(crystal_endpoint_apply_tests PRIVATE boot_core)
target_link_libraries(crystal_endpoint_apply_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME crystal_endpoint_apply_tests
  COMMAND crystal_endpoint_apply_tests)

add_executable(follow_controller_tests
  radio_core/follow_controller_tests.cpp)
target_include_directories(follow_controller_tests PRIVATE radio_core)
target_link_libraries(follow_controller_tests
  PRIVATE radio_core GTest::gtest_main)
add_test(NAME follow_controller_tests COMMAND follow_controller_tests)

add_executable(af_follow_adapter_tests radio_api/af_follow_adapter_tests.cpp)
target_link_libraries(af_follow_adapter_tests
  PRIVATE radio_api GTest::gtest_main)
add_test(NAME af_follow_adapter_tests COMMAND af_follow_adapter_tests)

add_executable(confirm_race_tests boot_core/confirm_race_tests.cpp)
target_link_libraries(confirm_race_tests
  PRIVATE boot_core GTest::gtest_main Threads::Threads)
add_test(NAME confirm_race_tests COMMAND confirm_race_tests)

add_executable(ram_confirm_consent_tests boot_core/ram_confirm_consent_tests.cpp)
target_link_libraries(ram_confirm_consent_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME ram_confirm_consent_tests COMMAND ram_confirm_consent_tests)

# ---- announcement on the local network in the composition (stage 1) ----
target_sources(composition PRIVATE
  ../components/composition/src/mdns_periodic.cpp)
target_link_libraries(composition PUBLIC net_shell_logic)

add_executable(mdns_periodic_tests composition/mdns_periodic_tests.cpp)
target_include_directories(mdns_periodic_tests PRIVATE net_shell)
target_link_libraries(mdns_periodic_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME mdns_periodic_tests COMMAND mdns_periodic_tests)

# ---- radio ports of the composition (stage 2) --------------------------
target_sources(composition PRIVATE
  ../components/composition/src/late_tuner_control.cpp
  ../components/composition/src/late_radio_scan.cpp
  ../components/composition/src/late_signal_meter.cpp
  ../components/composition/src/late_antenna_curve.cpp
  ../components/composition/src/late_crystal_job.cpp
  ../components/composition/src/late_radio_calibration.cpp
  ../components/composition/src/radio_ports.cpp)
target_link_libraries(composition PUBLIC radio_core)

foreach(radio_port late_tuner_control late_radio_scan late_signal_meter
    radio_ports)
  add_executable(${radio_port}_tests composition/${radio_port}_tests.cpp)
  target_link_libraries(${radio_port}_tests PRIVATE composition
    GTest::gtest_main)
  add_test(NAME ${radio_port}_tests COMMAND ${radio_port}_tests)
endforeach()

add_executable(late_antenna_curve_tests
  composition/late_antenna_curve_tests.cpp)
target_include_directories(late_antenna_curve_tests PRIVATE net_api)
target_link_libraries(late_antenna_curve_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME late_antenna_curve_tests COMMAND late_antenna_curve_tests)

add_executable(late_crystal_job_tests
  composition/late_crystal_job_tests.cpp)
target_include_directories(late_crystal_job_tests PRIVATE net_api)
target_link_libraries(late_crystal_job_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME late_crystal_job_tests COMMAND late_crystal_job_tests)

add_executable(late_radio_calibration_tests
  composition/late_radio_calibration_tests.cpp)
target_include_directories(late_radio_calibration_tests PRIVATE net_api)
target_link_libraries(late_radio_calibration_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME late_radio_calibration_tests
  COMMAND late_radio_calibration_tests)

# ---- health part bound after its group ----
target_sources(composition PRIVATE
  ../components/composition/src/late_health_part.cpp)
add_executable(late_health_part_tests composition/late_health_part_tests.cpp)
target_link_libraries(late_health_part_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME late_health_part_tests COMMAND late_health_part_tests)

# ---- dsp_shell: the DSP task on the board (5.11n) ----
add_library(dsp_shell_logic
  ../components/dsp_shell/src/dsp_task_plan.cpp
  ../components/dsp_shell/src/dsp_periodic.cpp
  ../components/dsp_shell/src/dsp_clock_adapter.cpp
  ../components/dsp_shell/src/idf_dsp_delay.cpp)
target_include_directories(dsp_shell_logic PUBLIC
  ../components/dsp_shell/include)
target_link_libraries(dsp_shell_logic PUBLIC dsp_core boot_shell_logic
  radio_shell_logic)

add_executable(dsp_shell_tests
  dsp_shell/absent_board_options_tests.cpp
  dsp_shell/idle_dsp_job_tests.cpp
  dsp_shell/dsp_task_plan_tests.cpp
  dsp_shell/dsp_periodic_tests.cpp
  dsp_shell/dsp_clock_adapter_tests.cpp
  dsp_shell/idf_dsp_delay_tests.cpp)
target_include_directories(dsp_shell_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(dsp_shell_tests PRIVATE
  DSP_PROGRAM_V5_PATH="${DSP_PROGRAM_V5}"
  DSP_PROGRAM_V6_PATH="${DSP_PROGRAM_V6}")
target_link_libraries(dsp_shell_tests PRIVATE dsp_shell_logic platform_core
  boot_shell_fakes
  GTest::gtest_main)
add_test(NAME dsp_shell_tests COMMAND dsp_shell_tests)
# ---- platform_core: the single owner of the audio SPI host (C2) ----
target_sources(platform_core PRIVATE
  ../components/platform_core/src/spi_session.cpp
  ../components/platform_core/src/shared_spi_bus.cpp)
foreach(spi_test shared_spi_bus shared_spi_bus_race)
  add_executable(${spi_test}_tests platform_core/${spi_test}_tests.cpp)
  target_link_libraries(${spi_test}_tests PRIVATE platform_core
    GTest::gtest_main Threads::Threads)
  add_test(NAME ${spi_test}_tests COMMAND ${spi_test}_tests)
endforeach()

# The one look at U3 of a boot, and its hand-over to esp_flash.
target_sources(storage_core PRIVATE
  ../components/storage_core/src/u3_boot_look.cpp
  ../components/storage_core/src/u3_recovery.cpp
  ../components/storage_core/src/u3_reader.cpp)

add_executable(u3_reader_tests storage_core/u3_reader_tests.cpp)
target_link_libraries(u3_reader_tests PRIVATE storage_core GTest::gtest_main)
add_test(NAME u3_reader_tests COMMAND u3_reader_tests)

add_executable(u3_composition_tests storage_core/u3_composition_tests.cpp)
target_compile_definitions(u3_composition_tests PRIVATE
  DIGIRADIO_COMPONENTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../components"
  DIGIRADIO_MAIN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../main")
target_link_libraries(u3_composition_tests PRIVATE GTest::gtest_main)
add_test(NAME u3_composition_tests COMMAND u3_composition_tests)

add_executable(u3_recovery_tests storage_core/u3_recovery_tests.cpp)
target_link_libraries(u3_recovery_tests PRIVATE storage_core
  GTest::gtest_main)
add_test(NAME u3_recovery_tests COMMAND u3_recovery_tests)

add_executable(u3_boot_look_tests storage_shell/u3_boot_look_tests.cpp)
target_include_directories(u3_boot_look_tests PRIVATE platform_core
  storage_core)
target_link_libraries(u3_boot_look_tests PRIVATE storage_attach
  GTest::gtest_main)
add_test(NAME u3_boot_look_tests COMMAND u3_boot_look_tests)

add_executable(u3_single_owner_tests storage_core/u3_single_owner_tests.cpp)
target_compile_definitions(u3_single_owner_tests PRIVATE
  DIGIRADIO_COMPONENTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../components")
target_link_libraries(u3_single_owner_tests PRIVATE GTest::gtest_main)
add_test(NAME u3_single_owner_tests COMMAND u3_single_owner_tests)

# Verdict of U3 after the boot.
target_sources(diag_board PRIVATE
  ../components/diag_board/src/u3_watch.cpp)

add_executable(u3_watch_tests diag_board/u3_watch_tests.cpp)
target_include_directories(u3_watch_tests PRIVATE diag_core storage_core
  platform_core ../components/storage_shell/include
  ../components/services_shell/include ../components/boot_core/include)
target_link_libraries(u3_watch_tests PRIVATE diag_board GTest::gtest_main)
add_test(NAME u3_watch_tests COMMAND u3_watch_tests)

add_executable(u3_watch_bare_tests diag_board/u3_watch_bare_tests.cpp)
target_include_directories(u3_watch_bare_tests PRIVATE diag_core storage_core
  platform_core)
target_link_libraries(u3_watch_bare_tests PRIVATE diag_board
  GTest::gtest_main)
add_test(NAME u3_watch_bare_tests COMMAND u3_watch_bare_tests)

add_executable(u3_watch_reader_tests
  diag_board/u3_watch_reader_tests.cpp)
target_include_directories(u3_watch_reader_tests PRIVATE diag_core
  storage_core platform_core)
target_link_libraries(u3_watch_reader_tests PRIVATE diag_board storage_core
  GTest::gtest_main)
add_test(NAME u3_watch_reader_tests COMMAND u3_watch_reader_tests)

add_executable(late_u3_activity_tests
  storage_core/late_u3_activity_tests.cpp)
target_include_directories(late_u3_activity_tests PRIVATE
  ../components/storage_core/include ../components/platform_core/include)
target_link_libraries(late_u3_activity_tests PRIVATE core GTest::gtest_main)
add_test(NAME late_u3_activity_tests COMMAND late_u3_activity_tests)

add_executable(msc_group_tests radio_core/msc_group_tests.cpp)
target_link_libraries(msc_group_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME msc_group_tests COMMAND msc_group_tests)

add_executable(mot_header_tests radio_core/mot_header_tests.cpp)
target_link_libraries(mot_header_tests PRIVATE radio_core GTest::gtest_main)
add_test(NAME mot_header_tests COMMAND mot_header_tests)

add_executable(slide_shelf_tests radio_core/slide_shelf_tests.cpp)
target_link_libraries(slide_shelf_tests PRIVATE radio_core GTest::gtest_main
  Threads::Threads)
add_test(NAME slide_shelf_tests COMMAND slide_shelf_tests)

add_executable(slide_memory_tests radio_shell/slide_memory_tests.cpp)
target_link_libraries(slide_memory_tests PRIVATE radio_shell_logic
  GTest::gtest_main)
add_test(NAME slide_memory_tests COMMAND slide_memory_tests)

add_executable(slide_assembler_tests radio_core/slide_assembler_tests.cpp)
target_link_libraries(slide_assembler_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME slide_assembler_tests COMMAND slide_assembler_tests)

add_executable(slide_collector_tests radio_core/slide_collector_tests.cpp
  radio_core/slide_presenter_tests.cpp)
target_link_libraries(slide_collector_tests PRIVATE radio_core
  GTest::gtest_main)
add_test(NAME slide_collector_tests COMMAND slide_collector_tests)

# ---- stand-ins of the routes not composed yet (stage 1) ----------------
add_executable(not_composed_tests composition/not_composed_tests.cpp)
target_link_libraries(not_composed_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME not_composed_tests COMMAND not_composed_tests)

# BT1058 firmware versions.
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_module_firmware.cpp)
add_executable(bt_version_tests bt1058/bt_version_tests.cpp)
target_link_libraries(bt_version_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_version_tests COMMAND bt_version_tests)

# BT1058 role on each firmware.
add_executable(bt_role_tests bt1058/bt_role_tests.cpp)
target_link_libraries(bt_role_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_role_tests COMMAND bt_role_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_role_setting.cpp)
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_module_identity.cpp)
add_executable(bt_firmware_cases_tests bt1058/bt_firmware_cases_tests.cpp)
target_include_directories(bt_firmware_cases_tests PRIVATE bt1058)
target_link_libraries(bt_firmware_cases_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_firmware_cases_tests COMMAND bt_firmware_cases_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_backoff.cpp)

# Diag check of the Bluetooth module.
target_sources(composition PRIVATE ../components/composition/src/bt_check.cpp)
add_executable(bt_check_tests composition/bt_check_tests.cpp)
target_link_libraries(bt_check_tests PRIVATE composition GTest::gtest_main)
add_test(NAME bt_check_tests COMMAND bt_check_tests)

# BT1058 speakers: search, connection, unpairing (cap. 7.B section 8).
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_speaker_lines.cpp)
add_executable(bt_speaker_line_tests bt1058/bt_speaker_line_tests.cpp)
target_link_libraries(bt_speaker_line_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_speaker_line_tests COMMAND bt_speaker_line_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_scan_run.cpp)
add_executable(bt_scan_run_tests bt1058/bt_scan_run_tests.cpp)
target_include_directories(bt_scan_run_tests PRIVATE bt1058)
target_link_libraries(bt_scan_run_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_scan_run_tests COMMAND bt_scan_run_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_a2dp_probe.cpp
  ../components/bt1058/src/bt_connect_run.cpp
  ../components/bt1058/src/bt_disconnect_run.cpp)
add_executable(bt_connect_run_tests bt1058/bt_connect_run_tests.cpp)
target_include_directories(bt_connect_run_tests PRIVATE bt1058)
target_link_libraries(bt_connect_run_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_connect_run_tests COMMAND bt_connect_run_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_paired_list.cpp
  ../components/bt1058/src/bt_forget_run.cpp
  ../components/bt1058/src/bt_job_run.cpp)
add_executable(bt_forget_run_tests bt1058/bt_forget_run_tests.cpp)
target_include_directories(bt_forget_run_tests PRIVATE bt1058)
target_link_libraries(bt_forget_run_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_forget_run_tests COMMAND bt_forget_run_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_audio_kick.cpp
  ../components/bt1058/src/bt_speaker_job.cpp)
add_executable(bt_speaker_job_tests bt1058/bt_speaker_job_tests.cpp)
target_include_directories(bt_speaker_job_tests PRIVATE bt1058)
target_link_libraries(bt_speaker_job_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_speaker_job_tests COMMAND bt_speaker_job_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_job_board.cpp)
add_executable(bt_job_board_tests bt1058/bt_job_board_tests.cpp)
target_include_directories(bt_job_board_tests PRIVATE bt1058)
target_link_libraries(bt_job_board_tests PRIVATE bt1058 GTest::gtest_main
  Threads::Threads)
add_test(NAME bt_job_board_tests COMMAND bt_job_board_tests)

# ---- adapters of the Bluetooth output (cap. 7.B section 8) -------------
add_library(bt_api ../components/bt_api/src/bt_speaker_nvs_store.cpp
  ../components/bt_api/src/bt_job_client.cpp
  ../components/bt_api/src/bt_discovery_adapter.cpp
  ../components/bt_api/src/bt_state_adapter.cpp
  ../components/bt_api/src/bt_control_adapter.cpp
  ../components/bt_api/src/bt_speaker_adapter.cpp
  ../components/bt_api/src/bt_peer_name.cpp)
target_include_directories(bt_api PUBLIC ../components/bt_api/include)
target_link_libraries(bt_api PUBLIC net_api bt1058 boot_shell_logic)
add_executable(bt_speaker_nvs_store_tests
  bt_api/bt_speaker_nvs_store_tests.cpp)
target_link_libraries(bt_speaker_nvs_store_tests PRIVATE bt_api
  boot_shell_fakes GTest::gtest_main)
add_test(NAME bt_speaker_nvs_store_tests COMMAND bt_speaker_nvs_store_tests)
add_executable(bt_adapter_api_tests bt_api/bt_adapter_tests.cpp)
target_include_directories(bt_adapter_api_tests PRIVATE bt1058 bt_api)
target_link_libraries(bt_adapter_api_tests PRIVATE bt_api boot_shell_fakes
  GTest::gtest_main Threads::Threads)
add_test(NAME bt_adapter_api_tests COMMAND bt_adapter_api_tests)
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_auto_reconnect.cpp)
target_sources(bt_api PRIVATE ../components/bt_api/src/bt_task_body.cpp)
add_executable(bt_reconnect_tests bt_api/bt_reconnect_tests.cpp)
target_include_directories(bt_reconnect_tests PRIVATE bt1058 bt_api)
target_link_libraries(bt_reconnect_tests PRIVATE bt_api boot_shell_fakes
  GTest::gtest_main Threads::Threads)
add_test(NAME bt_reconnect_tests COMMAND bt_reconnect_tests)
target_sources(bt_api PRIVATE ../components/bt_api/src/logging_uart.cpp)
add_executable(logging_uart_tests bt_api/logging_uart_tests.cpp)
target_include_directories(logging_uart_tests PRIVATE bt1058)
target_link_libraries(logging_uart_tests PRIVATE bt_api GTest::gtest_main)
add_test(NAME logging_uart_tests COMMAND logging_uart_tests)
# BT1058: PROFILE is read, saved and written once.
target_sources(boot_shell_logic PRIVATE
  ../components/boot_shell/src/nvs_bt_profile_memo.cpp)
target_link_libraries(boot_shell_logic PUBLIC bt1058)
add_executable(bt_profile_tests bt1058/bt_profile_tests.cpp)
target_include_directories(bt_profile_tests PRIVATE bt1058)
target_link_libraries(bt_profile_tests PRIVATE bt1058 boot_shell_fakes
  GTest::gtest_main)
add_test(NAME bt_profile_tests COMMAND bt_profile_tests)

# ---- route groups the image composes ----------------------------------
add_executable(composed_routes_tests composition/composed_routes_tests.cpp)
target_include_directories(composed_routes_tests PRIVATE
  ../components/composition/include)
target_link_libraries(composed_routes_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME composed_routes_tests COMMAND composed_routes_tests)

# The update page (net_shell/www) is JavaScript: node runs its tests. A
# missing node stops the configuration, so they are never skipped.
find_program(NODE_EXECUTABLE node REQUIRED)
foreach(page_test sha256 version manifest image_check flow delivery page
    notes)
  add_test(NAME update_page_${page_test}_tests COMMAND ${NODE_EXECUTABLE}
    --test ${CMAKE_CURRENT_SOURCE_DIR}/js/${page_test}.test.js)
endforeach()
add_test(NAME setup_page_tests COMMAND ${NODE_EXECUTABLE}
  --test ${CMAKE_CURRENT_SOURCE_DIR}/js/setup_page.test.js)
# The page of the radio at its own address (net_shell/www/radio).
foreach(page_test api models password page)
  add_test(NAME radio_page_${page_test}_tests COMMAND ${NODE_EXECUTABLE}
    --test ${CMAKE_CURRENT_SOURCE_DIR}/js/radio_${page_test}.test.js)
endforeach()
add_test(NAME release_tool_tests COMMAND ${NODE_EXECUTABLE}
  --test ${CMAKE_CURRENT_SOURCE_DIR}/js/make_manifest.test.js)
add_test(NAME page_file_tool_js_tests COMMAND ${NODE_EXECUTABLE}
  --test ${CMAKE_CURRENT_SOURCE_DIR}/js/make_page_file.test.js)

# Round trip of the page file: the release tool writes it from the radio
# page packed as the firmware packs it, and the firmware's parser reads it.
set(page_dir ${CMAKE_CURRENT_SOURCE_DIR}/../components/net_shell)
set(tool_gzip ${CMAKE_CURRENT_BINARY_DIR}/page_tool/radio.html.gz)
set(tool_file ${CMAKE_CURRENT_BINARY_DIR}/page_tool/radio-page.pg)
add_custom_command(OUTPUT ${tool_gzip} ${tool_file}
  COMMAND ${CMAKE_COMMAND} -E make_directory
    ${CMAKE_CURRENT_BINARY_DIR}/page_tool
  COMMAND ${CMAKE_COMMAND} -DPAGE=${page_dir}/www/radio.html
    -DPACKED=${tool_gzip} -P ${page_dir}/gzip_page.cmake
  COMMAND ${NODE_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/../tools/release/make_page_file.js
    ${tool_gzip} ${tool_file}
  DEPENDS ${page_dir}/www/radio.html ${page_dir}/gzip_page.cmake
    ${CMAKE_CURRENT_SOURCE_DIR}/../tools/release/make_page_file.js
    ${CMAKE_CURRENT_SOURCE_DIR}/../tools/release/page_file_constants.js
  VERBATIM)
add_custom_target(page_tool_file DEPENDS ${tool_file})
add_executable(page_file_tool_tests net_shell/page_file_tool_tests.cpp)
add_dependencies(page_file_tool_tests page_tool_file)
target_compile_definitions(page_file_tool_tests PRIVATE
  PAGE_GZIP_PATH="${tool_gzip}" PAGE_FILE_PATH="${tool_file}")
target_link_libraries(page_file_tool_tests PRIVATE net_shell_logic
  GTest::gtest_main)
add_test(NAME page_file_tool_tests COMMAND page_file_tool_tests)
add_executable(site_consent_hook_tests boot_core/site_consent_hook_tests.cpp)
target_link_libraries(site_consent_hook_tests
  PRIVATE boot_core GTest::gtest_main Threads::Threads)
target_include_directories(site_consent_hook_tests PRIVATE
  ../components/boot_shell/include)
add_test(NAME site_consent_hook_tests COMMAND site_consent_hook_tests)
add_executable(site_consent_follow_tests boot_core/site_consent_follow_tests.cpp)
target_link_libraries(site_consent_follow_tests
  PRIVATE boot_core GTest::gtest_main Threads::Threads)
add_test(NAME site_consent_follow_tests COMMAND site_consent_follow_tests)

# The test site of the emulator is refused outside a test build.
set(test_site ${CMAKE_CURRENT_SOURCE_DIR}/../main/test_site.cmake)
foreach(case "none;;OFF" "test;https://t.example/m.json;ON"
        "release;https://t.example/m.json;OFF" "http;http://t.example/m;ON")
    list(GET case 0 name)
    list(GET case 1 url)
    list(GET case 2 build)
    add_test(NAME test_site_${name}
        COMMAND ${CMAKE_COMMAND} "-DURL=${url}" "-DTEST_BUILD=${build}"
            -P ${test_site})
endforeach()
set_tests_properties(test_site_release test_site_http
    PROPERTIES WILL_FAIL TRUE)

# Setup access point, the logic (AP-N1 to AP-N5). Block of its own: the web
# part (AP-N8, AP-N9) has another.
add_library(setup_ap_policy
  ../components/setup_ap/src/ap_ssid.cpp
  ../components/setup_ap/src/ap_passphrase.cpp
  ../components/setup_ap/src/access_point_policy.cpp
  ../components/setup_ap/src/ap_state_cell.cpp
  ../components/setup_ap/src/board_ap_config.cpp
  ../components/setup_ap/src/access_point_controller.cpp
  ../components/setup_ap/src/setup_ap_section.cpp
  ../components/setup_ap/src/dormant_periodic.cpp)
target_include_directories(setup_ap_policy PUBLIC
  ../components/setup_ap/include)
target_link_libraries(setup_ap_policy PUBLIC core boot_core)

add_executable(ap_values_tests setup_ap/ap_values_tests.cpp)
target_link_libraries(ap_values_tests PRIVATE setup_ap_policy
  GTest::gtest_main)
add_test(NAME ap_values_tests COMMAND ap_values_tests)

add_executable(ap_policy_tests setup_ap/ap_opening_tests.cpp
  setup_ap/ap_closing_tests.cpp)
target_include_directories(ap_policy_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ap_policy_tests PRIVATE setup_ap_policy
  GTest::gtest_main)
add_test(NAME ap_policy_tests COMMAND ap_policy_tests)

find_package(Threads REQUIRED)
add_executable(ap_shared_tests setup_ap/ap_state_cell_tests.cpp
  setup_ap/board_ap_config_tests.cpp)
target_include_directories(ap_shared_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ap_shared_tests PRIVATE setup_ap_policy
  GTest::gtest_main Threads::Threads)
add_test(NAME ap_shared_tests COMMAND ap_shared_tests)

add_executable(ap_controller_tests setup_ap/ap_controller_tests.cpp)
target_include_directories(ap_controller_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ap_controller_tests PRIVATE setup_ap_policy
  GTest::gtest_main)
add_test(NAME ap_controller_tests COMMAND ap_controller_tests)

add_executable(ap_health_tests setup_ap/ap_health_tests.cpp)
target_link_libraries(ap_health_tests PRIVATE setup_ap_policy
  GTest::gtest_main)
add_test(NAME ap_health_tests COMMAND ap_health_tests)

# Setup access point, the shell (AP-N6). The IDF seam is compiled for the
# target only.
add_library(setup_ap_shell_logic
  ../components/setup_ap_shell/src/radio_scanner.cpp
  ../components/setup_ap_shell/src/soft_access_point.cpp)
target_include_directories(setup_ap_shell_logic PUBLIC
  ../components/setup_ap_shell/include ../components/boot_shell/include)
target_include_directories(setup_ap_shell_logic PUBLIC
  ../components/net_api/include)
target_link_libraries(setup_ap_shell_logic PUBLIC setup_ap_policy
  boot_shell_logic)

add_executable(soft_access_point_tests
  setup_ap_shell/soft_access_point_tests.cpp)
target_link_libraries(soft_access_point_tests PRIVATE setup_ap_shell_logic
  GTest::gtest_main)
add_test(NAME soft_access_point_tests COMMAND soft_access_point_tests)

add_executable(protocomm_link_tests ble_shell/protocomm_link_tests.cpp)
target_include_directories(protocomm_link_tests PRIVATE ble_maint)
target_link_libraries(protocomm_link_tests PRIVATE ble_shell_logic
  GTest::gtest_main)
add_test(NAME protocomm_link_tests COMMAND protocomm_link_tests)

add_executable(ble_stack_down_tests ble_shell/ble_stack_down_tests.cpp)
target_include_directories(ble_stack_down_tests PRIVATE ble_maint)
target_link_libraries(ble_stack_down_tests PRIVATE ble_shell_logic
  GTest::gtest_main)
add_test(NAME ble_stack_down_tests COMMAND ble_stack_down_tests)

add_executable(ble_endpoint_table_tests
  ble_shell/ble_endpoint_table_tests.cpp)
target_link_libraries(ble_endpoint_table_tests PRIVATE ble_shell_logic
  GTest::gtest_main)
add_test(NAME ble_endpoint_table_tests COMMAND ble_endpoint_table_tests)

add_executable(device_name_tests ble_maint/device_name_tests.cpp)
target_link_libraries(device_name_tests PRIVATE ble_maint GTest::gtest_main)
add_test(NAME device_name_tests COMMAND device_name_tests)

add_executable(announcing_credential_sink_tests
  boot_core/announcing_credential_sink_tests.cpp)
target_link_libraries(announcing_credential_sink_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME announcing_credential_sink_tests
  COMMAND announcing_credential_sink_tests)

add_executable(saved_credentials_join_tests
  boot_core/saved_credentials_join_tests.cpp)
target_link_libraries(saved_credentials_join_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME saved_credentials_join_tests
  COMMAND saved_credentials_join_tests)

# Setup access point, the part of the web page (AP-N8, AP-N9). The routes
# of net_api are not linked: only their ports are used.
add_library(setup_ap_web
  ../components/setup_ap/src/rank_networks.cpp
  ../components/setup_ap/src/wifi_scan_adapter.cpp
  ../components/setup_ap/src/wifi_setup_adapter.cpp)
target_include_directories(setup_ap_web PUBLIC
  ../components/setup_ap/include ../components/net_api/include)
target_link_libraries(setup_ap_web PUBLIC boot_core core)

add_executable(wifi_scan_adapter_tests setup_ap/wifi_scan_tests.cpp)
target_link_libraries(wifi_scan_adapter_tests PRIVATE setup_ap_web
  GTest::gtest_main)
add_test(NAME wifi_scan_adapter_tests COMMAND wifi_scan_adapter_tests)

add_executable(wifi_setup_adapter_tests setup_ap/wifi_setup_tests.cpp)
target_link_libraries(wifi_setup_adapter_tests PRIVATE setup_ap_web
  GTest::gtest_main)
add_test(NAME wifi_setup_adapter_tests COMMAND wifi_setup_adapter_tests)

# The non-blocking scan of the radio, over a fake of its seam.
add_executable(radio_scanner_tests setup_ap_shell/radio_scanner_tests.cpp)
target_link_libraries(radio_scanner_tests PRIVATE setup_ap_shell_logic
  setup_ap_web GTest::gtest_main)
add_test(NAME radio_scanner_tests COMMAND radio_scanner_tests)

# The state of the access point for the pages (net_shell port).
add_executable(page_ap_state_tests
  setup_ap_shell/page_ap_state_tests.cpp)
target_include_directories(page_ap_state_tests PRIVATE
  ../components/net_shell/include)
target_link_libraries(page_ap_state_tests PRIVATE setup_ap_shell_logic
  GTest::gtest_main)
add_test(NAME page_ap_state_tests COMMAND page_ap_state_tests)

# The access point on the Wi-Fi task (AP-N12).
add_executable(dormant_periodic_tests setup_ap/dormant_periodic_tests.cpp)
target_include_directories(dormant_periodic_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR} ../components/net_shell/include)
target_link_libraries(dormant_periodic_tests PRIVATE setup_ap_shell_logic
  GTest::gtest_main)
add_test(NAME dormant_periodic_tests COMMAND dormant_periodic_tests)
# The fs task in the heartbeat monitor, over the volume on fakes.
add_library(storage_fs_task
  ../components/storage_shell/src/fs_task_plan.cpp
  ../components/storage_shell/src/monitor_heartbeat.cpp)
target_include_directories(storage_fs_task PUBLIC
  ../components/storage_shell/include)
target_link_libraries(storage_fs_task PUBLIC storage_core boot_core
  boot_shell_logic)

add_executable(monitor_heartbeat_tests
  storage_shell/monitor_heartbeat_tests.cpp)
target_include_directories(monitor_heartbeat_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(monitor_heartbeat_tests PRIVATE storage_fs_task
  storage_volume GTest::gtest_main)
add_test(NAME monitor_heartbeat_tests COMMAND monitor_heartbeat_tests)

# ---- composition in main/: the radio resumes by itself ----
foreach(glue_test resume_after_power resume_steps listener_ports
    resume_ramp resume_during_scan)
  add_executable(${glue_test}_tests
    main_glue/${glue_test}_tests.cpp
    ../main/services_wiring.cpp
    ../main/listener_wiring.cpp
    ../components/services_shell/src/locked_station_store.cpp)
  target_include_directories(${glue_test}_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR} ../main ../components/radio_api/include
    ../components/composition/include)
  target_sources(${glue_test}_tests PRIVATE
    ../components/composition/src/late_tuner_control.cpp
    ../components/composition/src/late_health_part.cpp)
  target_link_libraries(${glue_test}_tests PRIVATE compose_lib svc_shell_lib
    boot_shell_fakes net_api dsp_ports GTest::gtest_main)
  add_test(NAME ${glue_test}_tests COMMAND ${glue_test}_tests)
endforeach()

# The volume flow of the app over the composition of main/.
add_executable(app_contract_tests
  main_glue/app_contract_tests.cpp
  main_glue/app_meter_contract_tests.cpp
  main_glue/app_mixer_contract_tests.cpp
  main_glue/app_scene_mixer_contract_tests.cpp
  main_glue/app_profile_wait_tests.cpp
  main_glue/app_profile_path_tests.cpp
  main_glue/mailbox_wait_probe.cpp
  main_glue/recording_mixer_tests.cpp
  ../main/services_wiring.cpp
  ../main/listener_wiring.cpp
  ../components/services_shell/src/locked_station_store.cpp
  ../components/composition/src/late_tuner_control.cpp
  ../components/composition/src/late_health_part.cpp)
target_include_directories(app_contract_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/dsp_core
  ${CMAKE_CURRENT_SOURCE_DIR}/net_api
  ${CMAKE_CURRENT_SOURCE_DIR}/power_core
  ${CMAKE_CURRENT_SOURCE_DIR}/services ../main
  ../components/radio_api/include ../components/composition/include)
target_compile_definitions(app_contract_tests PRIVATE
  DSP_PROGRAM_V5_PATH="${DSP_PROGRAM_V5}"
  DSP_PROGRAM_V6_PATH="${DSP_PROGRAM_V6}"
  SELFBOOT_V5_PATH="${DSP_DATA}/selfboot_v5.bin"
  EEPROM_WRITER_PATH="${DSP_DATA}/eeprom_writer.bin")
target_link_libraries(app_contract_tests PRIVATE dsp_ports compose_lib
  svc_shell_lib boot_shell_fakes net_api composition GTest::gtest_main)
# The waits the adapters grant are read on their way into the mailbox
# (main_glue/mailbox_wait_probe.cpp): the name is AudioMailbox::awaitResult.
string(CONCAT MAILBOX_AWAIT _ZN3dsp12AudioMailbox11awaitResultENS0_6Ticket
  ENSt6chrono8durationIlSt5ratioILl1ELl1000EEEE)
target_link_options(app_contract_tests PRIVATE
  "LINKER:--wrap=${MAILBOX_AWAIT}")
set_source_files_properties(main_glue/mailbox_wait_probe.cpp PROPERTIES
  COMPILE_DEFINITIONS "DIGIRADIO_REAL_AWAIT=__real_${MAILBOX_AWAIT};\
DIGIRADIO_PROBED_AWAIT=__wrap_${MAILBOX_AWAIT}")
add_test(NAME app_contract_tests COMMAND app_contract_tests)

add_executable(ramp_unit_tests services/ramp_unit_tests.cpp)
target_link_libraries(ramp_unit_tests PRIVATE svc_playback GTest::gtest_main)
add_test(NAME ramp_unit_tests COMMAND ramp_unit_tests)

# The scan of the roaming and the one of the page take turns.
add_executable(roam_scanner_tests boot_shell/roam_scanner_tests.cpp)
target_include_directories(roam_scanner_tests PRIVATE boot_core
  setup_ap_shell)
target_link_libraries(roam_scanner_tests PRIVATE setup_ap_shell_logic
  setup_ap_web GTest::gtest_main)
add_test(NAME roam_scanner_tests COMMAND roam_scanner_tests)

add_executable(scan_turn_tests boot_shell/scan_turn_tests.cpp)
target_link_libraries(scan_turn_tests PRIVATE boot_shell_logic
  GTest::gtest_main)
add_test(NAME scan_turn_tests COMMAND scan_turn_tests)

# ---- diag_radio: the checks of the radio and of its image store ----
add_library(diag_radio
  ../components/diag_radio/src/late_radio_health.cpp
  ../components/diag_radio/src/radio_check.cpp
  ../components/diag_radio/src/si4684_store_check.cpp
  ../components/diag_radio/src/radio_checks.cpp)
target_include_directories(diag_radio PUBLIC
  ../components/diag_radio/include)
target_link_libraries(diag_radio PUBLIC diag_core diag_board radio_core
  radio_health)

add_executable(radio_checks_tests diag_radio/radio_checks_tests.cpp)
target_include_directories(radio_checks_tests PRIVATE diag_core)
target_link_libraries(radio_checks_tests PRIVATE diag_radio
  GTest::gtest_main)
add_test(NAME radio_checks_tests COMMAND radio_checks_tests)

add_executable(safe_copy_credentials_tests
  boot_core/safe_copy_credentials_tests.cpp)
target_link_libraries(safe_copy_credentials_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME safe_copy_credentials_tests
  COMMAND safe_copy_credentials_tests)

add_executable(joined_network_record_tests
  boot_core/joined_network_record_tests.cpp)
target_link_libraries(joined_network_record_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME joined_network_record_tests
  COMMAND joined_network_record_tests)

add_executable(nvs_safe_network_mirror_tests
  boot_shell/nvs_safe_network_mirror_tests.cpp)
target_link_libraries(nvs_safe_network_mirror_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME nvs_safe_network_mirror_tests
  COMMAND nvs_safe_network_mirror_tests)
# Only one file may write the safe Wi-Fi namespace.
add_test(NAME safe_wifi_single_writer COMMAND ${CMAKE_COMMAND}
  -DROOT=${CMAKE_CURRENT_SOURCE_DIR}/..
  -P ${CMAKE_CURRENT_SOURCE_DIR}/check_safe_wifi_writer.cmake)

add_executable(safe_network_mirror_job_tests
  boot_core/safe_network_mirror_job_tests.cpp)
target_link_libraries(safe_network_mirror_job_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME safe_network_mirror_job_tests
  COMMAND safe_network_mirror_job_tests)

add_executable(safe_copy_section_tests boot_core/safe_copy_section_tests.cpp)
target_link_libraries(safe_copy_section_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME safe_copy_section_tests COMMAND safe_copy_section_tests)

add_executable(wifi_station_joined_tests
  boot_shell/wifi_station_joined_tests.cpp)
target_link_libraries(wifi_station_joined_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME wifi_station_joined_tests COMMAND wifi_station_joined_tests)

add_executable(idf_linked_network_tests
  boot_shell/idf_linked_network_tests.cpp)
target_link_libraries(idf_linked_network_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME idf_linked_network_tests COMMAND idf_linked_network_tests)

# ---- stand-in of the saved audio profile (chapter 9) -------------------
target_sources(composition PRIVATE
  ../components/composition/src/no_stored_profile.cpp)
add_executable(no_stored_profile_tests
  composition/no_stored_profile_tests.cpp)
target_link_libraries(no_stored_profile_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME no_stored_profile_tests COMMAND no_stored_profile_tests)

# The recall of a saved station as main/ composes it (chapter 9).
add_executable(station_route_recall_tests
  main_glue/station_route_recall_tests.cpp
  ../main/station_routes.cpp)
target_include_directories(station_route_recall_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/services ../main
  ../components/composition/include)
target_link_libraries(station_route_recall_tests PRIVATE compose_lib
  svc_shell_lib net_api composition GTest::gtest_main)
add_test(NAME station_route_recall_tests COMMAND station_route_recall_tests)

# ---- the read of the release site, on the long worker ----
target_sources(composition PRIVATE
  ../components/composition/src/site_read_job.cpp
  ../components/composition/src/site_read_schedule.cpp
  ../components/composition/src/site_read_periodic.cpp)
target_link_libraries(composition PUBLIC net_api net_shell_logic)

# ---- the radio page from U3, on the fs task ----
target_sources(composition PRIVATE
  ../components/composition/src/page_loader.cpp
  ../components/composition/src/page_first_fill.cpp
  ../components/composition/src/page_files_hook.cpp)
target_link_libraries(composition PUBLIC storage_core)

add_executable(page_first_fill_tests composition/page_first_fill_tests.cpp)
target_include_directories(page_first_fill_tests PRIVATE net_shell)
target_link_libraries(page_first_fill_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME page_first_fill_tests COMMAND page_first_fill_tests)

add_executable(page_loader_tests composition/page_loader_tests.cpp)
target_include_directories(page_loader_tests PRIVATE net_shell)
target_link_libraries(page_loader_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME page_loader_tests COMMAND page_loader_tests)

add_executable(site_read_tests composition/site_read_tests.cpp)
target_include_directories(site_read_tests PRIVATE net_api)
target_link_libraries(site_read_tests PRIVATE composition boot_shell_fakes
  GTest::gtest_main Threads::Threads)
add_test(NAME site_read_tests COMMAND site_read_tests)

# ---- the state of the safe network, as the update page reads it ----
target_sources(composition PRIVATE
  ../components/composition/src/safe_network_status_adapter.cpp)

add_executable(safe_network_status_adapter_tests
  composition/safe_network_status_adapter_tests.cpp)
target_link_libraries(safe_network_status_adapter_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME safe_network_status_adapter_tests
  COMMAND safe_network_status_adapter_tests)

# ---- Low battery (gestione-alimentazione.md, Parte 3a) ----
add_executable(low_battery_tracker_tests
  power_core/low_battery_tracker_tests.cpp)
target_include_directories(low_battery_tracker_tests PRIVATE platform_core)
target_link_libraries(low_battery_tracker_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME low_battery_tracker_tests COMMAND low_battery_tracker_tests)

add_executable(battery_cutoff_tests composition/battery_cutoff_tests.cpp)
target_include_directories(battery_cutoff_tests PRIVATE power_core
  platform_core services ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/services)
target_link_libraries(battery_cutoff_tests PRIVATE composition
  recovery_shell svc_sleep GTest::gtest_main)
add_test(NAME battery_cutoff_tests COMMAND battery_cutoff_tests)

add_executable(gauge_setup_tests power_core/gauge_setup_tests.cpp)
target_include_directories(gauge_setup_tests PRIVATE platform_core)
target_link_libraries(gauge_setup_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME gauge_setup_tests COMMAND gauge_setup_tests)

target_sources(composition PRIVATE
  ../components/composition/src/battery_update_power.cpp)
add_executable(battery_update_power_tests
  composition/battery_update_power_tests.cpp)
target_link_libraries(battery_update_power_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME battery_update_power_tests COMMAND battery_update_power_tests)

target_sources(composition PRIVATE
  ../components/composition/src/boot_format_window.cpp)
add_executable(boot_format_window_tests
  composition/boot_format_window_tests.cpp)
target_link_libraries(boot_format_window_tests PRIVATE composition
  GTest::gtest_main)
add_test(NAME boot_format_window_tests COMMAND boot_format_window_tests)

add_executable(electrical_tests net_api/electrical_tests.cpp)
target_include_directories(electrical_tests PRIVATE power_core . net_api)
target_link_libraries(electrical_tests PRIVATE net_api GTest::gtest_main)
add_test(NAME electrical_tests COMMAND electrical_tests)

add_executable(electrical_round_tests net_api/electrical_round_tests.cpp)
target_include_directories(electrical_round_tests PRIVATE power_core .
  net_api platform_core)
target_link_libraries(electrical_round_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME electrical_round_tests COMMAND electrical_round_tests)

add_executable(battery_management_tests net_api/battery_management_tests.cpp)
target_include_directories(battery_management_tests PRIVATE power_core)
target_link_libraries(battery_management_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME battery_management_tests COMMAND battery_management_tests)

# ---- BT1058: the settings wait for the audio clock of the DSP ----
target_sources(bt_api PRIVATE ../components/bt_api/src/bt_dsp_clock_adapter.cpp)
target_link_libraries(bt_api PUBLIC dsp_core)

add_executable(bt_dsp_wait_tests bt1058/bt_dsp_wait_tests.cpp)
target_include_directories(bt_dsp_wait_tests PRIVATE bt1058)
target_link_libraries(bt_dsp_wait_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_dsp_wait_tests COMMAND bt_dsp_wait_tests)

add_executable(bt_dsp_clock_adapter_tests
  bt_api/bt_dsp_clock_adapter_tests.cpp)
target_link_libraries(bt_dsp_clock_adapter_tests PRIVATE bt_api
  GTest::gtest_main)
add_test(NAME bt_dsp_clock_adapter_tests COMMAND bt_dsp_clock_adapter_tests)

# P3: the stream format the BT1058 tells by itself.
target_sources(bt1058 PRIVATE ../components/bt1058/src/bt_stream_record.cpp)
add_executable(bt_stream_tests bt1058/bt_stream_tests.cpp)
target_include_directories(bt_stream_tests PRIVATE bt1058)
target_link_libraries(bt_stream_tests PRIVATE bt1058 GTest::gtest_main)
add_test(NAME bt_stream_tests COMMAND bt_stream_tests)

# The rate told by the service, as the diag check judges it.
target_link_libraries(bt_stream_tests PRIVATE composition)

add_executable(brownout_tally_tests boot_core/brownout_tally_tests.cpp)
target_include_directories(brownout_tally_tests PRIVATE boot_core)
target_link_libraries(brownout_tally_tests PRIVATE boot_core GTest::gtest_main)
add_test(NAME brownout_tally_tests COMMAND brownout_tally_tests)

# ---- chip states of the health card, from the diagnostics ----------------
target_sources(composition PRIVATE
  ../components/composition/src/chip_identity_source.cpp)
add_executable(chip_identity_source_tests
  composition/chip_identity_source_tests.cpp)
target_include_directories(chip_identity_source_tests PRIVATE diag_core
  boot_core)
target_link_libraries(chip_identity_source_tests PRIVATE composition net_api
  GTest::gtest_main)
add_test(NAME chip_identity_source_tests COMMAND chip_identity_source_tests)

add_executable(charge_level_tests power_core/charge_level_tests.cpp)
target_link_libraries(charge_level_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME charge_level_tests COMMAND charge_level_tests)

# ---- the charge voltage limit and the full mark (v0.13.6) ----
add_executable(charge_voltage_tests power_core/charge_voltage_tests.cpp)
target_include_directories(charge_voltage_tests PRIVATE platform_core)
target_link_libraries(charge_voltage_tests PRIVATE power_core
  GTest::gtest_main)
add_test(NAME charge_voltage_tests COMMAND charge_voltage_tests)

add_executable(full_mark_tests power_core/full_mark_tests.cpp)
target_link_libraries(full_mark_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME full_mark_tests COMMAND full_mark_tests)

add_executable(nvs_full_charge_tests power_shell/nvs_full_charge_tests.cpp)
target_include_directories(nvs_full_charge_tests PRIVATE platform_core
  boot_shell power_core)
target_link_libraries(nvs_full_charge_tests PRIVATE power_shell_logic
  boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_full_charge_tests COMMAND nvs_full_charge_tests)

# ---- the switch-on by a listening command (v0.13.5) ----
target_sources(composition PRIVATE
  ../components/composition/src/listen_starter.cpp
  ../components/composition/src/quiet_sequence.cpp
  ../components/composition/src/listen_stopper.cpp
  ../components/composition/src/sleep_off.cpp
  ../components/composition/src/idle_off_keeper.cpp)
target_link_libraries(composition PUBLIC compose_lib)
add_executable(listen_starter_tests composition/listen_starter_tests.cpp
  composition/stop_hold_tests.cpp)
target_include_directories(listen_starter_tests PRIVATE power_core
  platform_core services ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(listen_starter_tests PRIVATE composition compose_lib
  svc_sleep GTest::gtest_main)
add_test(NAME listen_starter_tests COMMAND listen_starter_tests)

# ---- installer of the recovery image (immagine-di-recupero.md, 5) ----
add_library(recovery_core
  ../components/recovery_core/src/digest_hex.cpp
  ../components/recovery_core/src/image_url.cpp
  ../components/recovery_core/src/image_version.cpp
  ../components/recovery_core/src/app_image.cpp
  ../components/recovery_core/src/recovery_entry.cpp
  ../components/recovery_core/src/install_preconditions.cpp
  ../components/recovery_core/src/recovery_target.cpp
  ../components/recovery_core/src/image_check.cpp
  ../components/recovery_core/src/slot_image_writer.cpp
  ../components/recovery_core/src/install_journal.cpp
  ../components/recovery_core/src/install_gate.cpp
  ../components/recovery_core/src/recovery_installer.cpp
  ../components/recovery_core/src/install_timer.cpp
  ../components/recovery_core/src/interrupted_slot.cpp
  ../components/recovery_core/src/slot_preservation.cpp)
target_include_directories(recovery_core PUBLIC
  ../components/recovery_core/include)
target_link_libraries(recovery_core PUBLIC core boot_core)

add_executable(recovery_entry_tests recovery_core/recovery_entry_tests.cpp)
target_link_libraries(recovery_entry_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME recovery_entry_tests COMMAND recovery_entry_tests)

add_executable(install_preconditions_tests
  recovery_core/install_preconditions_tests.cpp)
target_link_libraries(install_preconditions_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME install_preconditions_tests COMMAND install_preconditions_tests)

add_executable(recovery_target_tests recovery_core/recovery_target_tests.cpp)
target_link_libraries(recovery_target_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME recovery_target_tests COMMAND recovery_target_tests)

add_executable(image_check_tests recovery_core/image_check_tests.cpp)
target_link_libraries(image_check_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME image_check_tests COMMAND image_check_tests)

add_executable(slot_image_writer_tests
  recovery_core/slot_image_writer_tests.cpp)
target_link_libraries(slot_image_writer_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME slot_image_writer_tests COMMAND slot_image_writer_tests)

add_executable(recovery_installer_tests
  recovery_core/recovery_installer_tests.cpp)
target_link_libraries(recovery_installer_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME recovery_installer_tests COMMAND recovery_installer_tests)

add_executable(install_restore_tests
  recovery_core/install_restore_tests.cpp)
target_link_libraries(install_restore_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME install_restore_tests COMMAND install_restore_tests)

add_executable(install_deadline_tests
  recovery_core/install_deadline_tests.cpp)
target_link_libraries(install_deadline_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME install_deadline_tests COMMAND install_deadline_tests)

add_executable(install_cut_tests recovery_core/install_cut_tests.cpp)
target_link_libraries(install_cut_tests PRIVATE recovery_core
  GTest::gtest_main)
# One entry per try keeps each under the time limit of slow sanitizer runs.
# The last entry takes every test the others do not, so none is left out.
set(cut_tries AtTheFirstTry AtTheSecondTry AtTheThirdTry)
foreach(try IN LISTS cut_tries)
  add_test(NAME install_cut_tests_${try}
    COMMAND install_cut_tests --gtest_filter=*${try})
endforeach()
list(TRANSFORM cut_tries PREPEND "*" OUTPUT_VARIABLE cut_filters)
list(JOIN cut_filters ":" cut_others)
add_test(NAME install_cut_tests
  COMMAND install_cut_tests --gtest_filter=-${cut_others})

add_executable(install_safe_race_tests
  recovery_core/install_safe_race_tests.cpp)
target_link_libraries(install_safe_race_tests PRIVATE recovery_core
  GTest::gtest_main)
add_test(NAME install_safe_race_tests COMMAND install_safe_race_tests)

# ---- board side of the recovery installer ----
add_library(recovery_shell
  ../components/recovery_shell/src/esp_sha256.cpp
  ../components/recovery_shell/src/idf_slot_flash.cpp
  ../components/recovery_shell/src/psram_image.cpp
  ../components/recovery_shell/src/psram_backup.cpp
  ../components/recovery_shell/src/https_image_fetch.cpp
  ../components/recovery_shell/src/slot_claim.cpp
  ../components/recovery_shell/src/claiming_ota_sink.cpp
  ../components/recovery_shell/src/install_lock.cpp
  ../components/recovery_shell/src/flash_busy_state.cpp
  ../components/recovery_shell/src/nvs_install_record.cpp
  ../components/recovery_shell/src/board_install_facts.cpp
  ../components/recovery_shell/src/recovery_job.cpp
  ../components/recovery_shell/src/recovery_periodic.cpp
  ../components/recovery_shell/src/health_install_report.cpp)
target_include_directories(recovery_shell PUBLIC
  ../components/recovery_shell/include
  ../components/net_shell/include)
target_link_libraries(recovery_shell PUBLIC recovery_core boot_shell_logic
  platform_core power_core net_api)

add_executable(idf_slot_flash_tests
  recovery_shell/idf_slot_flash_tests.cpp)
target_link_libraries(idf_slot_flash_tests PRIVATE recovery_shell
  boot_shell_fakes GTest::gtest_main)
add_test(NAME idf_slot_flash_tests COMMAND idf_slot_flash_tests)

add_executable(image_fetch_tests recovery_shell/image_fetch_tests.cpp)
target_link_libraries(image_fetch_tests PRIVATE recovery_shell
  boot_shell_fakes net_api GTest::gtest_main)
add_test(NAME image_fetch_tests COMMAND image_fetch_tests)

add_executable(slot_claim_tests recovery_shell/slot_claim_tests.cpp)
target_include_directories(slot_claim_tests PRIVATE platform_core power_core)
target_link_libraries(slot_claim_tests PRIVATE recovery_shell
  GTest::gtest_main)
add_test(NAME slot_claim_tests COMMAND slot_claim_tests)

add_executable(flash_busy_state_tests
  recovery_shell/flash_busy_state_tests.cpp)
target_include_directories(flash_busy_state_tests PRIVATE platform_core
  power_core)
target_link_libraries(flash_busy_state_tests PRIVATE recovery_shell
  GTest::gtest_main)
add_test(NAME flash_busy_state_tests COMMAND flash_busy_state_tests)

add_executable(install_record_tests
  recovery_shell/install_record_tests.cpp)
target_link_libraries(install_record_tests PRIVATE recovery_shell
  boot_shell_fakes GTest::gtest_main)
add_test(NAME install_record_tests COMMAND install_record_tests)

add_executable(recovery_member_tests net_api/recovery_member_tests.cpp)
target_link_libraries(recovery_member_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME recovery_member_tests COMMAND recovery_member_tests)

add_executable(board_install_facts_tests
  recovery_shell/board_install_facts_tests.cpp)
target_include_directories(board_install_facts_tests PRIVATE platform_core
  power_core)
target_link_libraries(board_install_facts_tests PRIVATE recovery_shell
  GTest::gtest_main)
add_test(NAME board_install_facts_tests COMMAND board_install_facts_tests)

add_executable(recovery_job_tests recovery_shell/recovery_job_tests.cpp)
target_include_directories(recovery_job_tests PRIVATE platform_core
  power_core)
target_link_libraries(recovery_job_tests PRIVATE recovery_shell
  boot_shell_fakes GTest::gtest_main)
add_test(NAME recovery_job_tests COMMAND recovery_job_tests)

add_executable(recovery_worker_tests
  recovery_shell/recovery_worker_tests.cpp)
target_include_directories(recovery_worker_tests PRIVATE platform_core
  power_core boot_shell)
target_link_libraries(recovery_worker_tests PRIVATE recovery_shell
  net_shell_logic boot_shell_fakes GTest::gtest_main Threads::Threads)
add_test(NAME recovery_worker_tests COMMAND recovery_worker_tests)

add_executable(recovery_periodic_tests
  recovery_shell/recovery_periodic_tests.cpp)
target_link_libraries(recovery_periodic_tests PRIVATE recovery_shell
  GTest::gtest_main)
add_test(NAME recovery_periodic_tests COMMAND recovery_periodic_tests)

add_executable(health_install_report_tests
  recovery_shell/health_install_report_tests.cpp)
target_link_libraries(health_install_report_tests PRIVATE recovery_shell
  GTest::gtest_main)
add_test(NAME health_install_report_tests
  COMMAND health_install_report_tests)

# The real board adapter of the recovery flash, over stand-ins of ESP-IDF.
add_executable(recovery_flash_guard_tests
  recovery_shell/recovery_flash_guard_tests.cpp
  ../components/recovery_shell/src/idf_recovery_flash_api.cpp)
target_include_directories(recovery_flash_guard_tests PRIVATE
  recovery_shell/idf_stubs)
target_link_libraries(recovery_flash_guard_tests PRIVATE recovery_shell
  GTest::gtest_main)
add_test(NAME recovery_flash_guard_tests COMMAND recovery_flash_guard_tests)
# ---- the pending restart port (job 8c) ----
add_executable(boot_restart_pending_tests
  boot_core/boot_restart_pending_tests.cpp)
target_link_libraries(boot_restart_pending_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME boot_restart_pending_tests COMMAND boot_restart_pending_tests)

# Lavoro 1-BT: whether the Bluetooth speaker is listening.
target_sources(bt1058 PRIVATE
  ../components/bt1058/src/bt_speaker_listening.cpp)
target_sources(bt_api PRIVATE
  ../components/bt_api/src/speaker_listening_adapter.cpp)
target_include_directories(bt_api PUBLIC ../components/services/include)

add_executable(bt_listening_tests bt1058/bt_listening_tests.cpp)
target_include_directories(bt_listening_tests PRIVATE bt1058)
target_link_libraries(bt_listening_tests PRIVATE bt1058 GTest::gtest_main
  Threads::Threads)
add_test(NAME bt_listening_tests COMMAND bt_listening_tests)

add_executable(speaker_port_tests bt_api/speaker_port_tests.cpp)
target_include_directories(speaker_port_tests PRIVATE bt1058 bt_api)
target_link_libraries(speaker_port_tests PRIVATE bt_api boot_shell_fakes
  GTest::gtest_main Threads::Threads)
add_test(NAME speaker_port_tests COMMAND speaker_port_tests)

add_executable(idle_speaker_tests composition/idle_speaker_tests.cpp)
target_include_directories(idle_speaker_tests PRIVATE bt1058 bt_api
  power_core platform_core services composition ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(idle_speaker_tests PRIVATE bt_api boot_shell_fakes
  composition compose_lib svc_sleep GTest::gtest_main Threads::Threads)
add_test(NAME idle_speaker_tests COMMAND idle_speaker_tests)

add_executable(sound_refusals_tests
  net_api/sound_refusals_tests.cpp)
target_link_libraries(sound_refusals_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME sound_refusals_tests COMMAND sound_refusals_tests)
target_sources(net_api PRIVATE
  ../components/net_api/src/sound_refusals.cpp)

add_executable(scene_mixer_codec_tests
  net_api/scene_mixer_codec_tests.cpp)
target_link_libraries(scene_mixer_codec_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME scene_mixer_codec_tests COMMAND scene_mixer_codec_tests)
target_sources(net_api PRIVATE
  ../components/net_api/src/sound_json.cpp)
target_sources(net_api PRIVATE
  ../components/net_api/src/scene_mixer_serialize_codec.cpp)
target_sources(net_api PRIVATE
  ../components/net_api/src/scene_mixer_parse_codec.cpp)

add_executable(scene_shelf_codec_tests
  net_api/scene_shelf_codec_tests.cpp)
target_link_libraries(scene_shelf_codec_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME scene_shelf_codec_tests COMMAND scene_shelf_codec_tests)
target_sources(net_api PRIVATE
  ../components/net_api/src/scene_shelf_codec.cpp)

add_executable(equalizer_codec_tests
  net_api/equalizer_codec_tests.cpp)
target_link_libraries(equalizer_codec_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME equalizer_codec_tests COMMAND equalizer_codec_tests)
target_sources(net_api PRIVATE
  ../components/net_api/src/equalizer_serialize_codec.cpp)
target_sources(net_api PRIVATE
  ../components/net_api/src/equalizer_parse_codec.cpp)

add_executable(output_codec_tests
  net_api/output_codec_tests.cpp)
target_link_libraries(output_codec_tests PRIVATE net_api
  GTest::gtest_main)
add_test(NAME output_codec_tests COMMAND output_codec_tests)
target_sources(net_api PRIVATE
  ../components/net_api/src/output_serialize_codec.cpp)
target_sources(net_api PRIVATE
  ../components/net_api/src/output_parse_codec.cpp)
# ---- the sleep of the Wi-Fi station follows VBUS (R2b) ----
target_sources(composition PRIVATE
  ../components/composition/src/wifi_sleep_keeper.cpp)
add_executable(wifi_sleep_keeper_tests
  composition/wifi_sleep_keeper_tests.cpp)
target_include_directories(wifi_sleep_keeper_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(wifi_sleep_keeper_tests PRIVATE composition power_core
  GTest::gtest_main)
add_test(NAME wifi_sleep_keeper_tests COMMAND wifi_sleep_keeper_tests)

# ---- ordered switch-off and idle switch-off (audio completo) ----
add_executable(idle_listening_tests composition/idle_listening_tests.cpp
  composition/idle_install_tests.cpp)
target_include_directories(idle_listening_tests PRIVATE power_core
  platform_core services ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(idle_listening_tests PRIVATE composition compose_lib
  recovery_shell svc_sleep GTest::gtest_main)
add_test(NAME idle_listening_tests COMMAND idle_listening_tests)

add_executable(sleep_off_tests composition/sleep_off_tests.cpp)
target_include_directories(sleep_off_tests PRIVATE power_core
  platform_core services ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/services)
target_link_libraries(sleep_off_tests PRIVATE composition compose_lib
  svc_sleep GTest::gtest_main)
add_test(NAME sleep_off_tests COMMAND sleep_off_tests)

add_executable(idle_off_tests power_core/idle_off_tests.cpp)
target_link_libraries(idle_off_tests PRIVATE power_core GTest::gtest_main)
add_test(NAME idle_off_tests COMMAND idle_off_tests)

# ---- the analog gate while a restart is pending (job 8c) ----
add_executable(analog_gate_restart_tests
  platform_core/analog_gate_restart_tests.cpp)
target_include_directories(analog_gate_restart_tests PRIVATE platform_core
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(analog_gate_restart_tests PRIVATE platform_core
  GTest::gtest_main)
add_test(NAME analog_gate_restart_tests COMMAND analog_gate_restart_tests)

# ---- BOOT button after the boot (lavoro8-e-ascolto-bt-boot.md 4.3) -------
add_library(button_core
  ../components/button_core/src/button_words.cpp
  ../components/button_core/src/edge_ring.cpp
  ../components/button_core/src/gesture_reader.cpp
  ../components/button_core/src/power_toggle.cpp
  ../components/button_core/src/button_job.cpp
  ../components/button_core/src/button_health.cpp)
target_include_directories(button_core PUBLIC
  ../components/button_core/include)
target_link_libraries(button_core PUBLIC core boot_core net_api power_core
  platform_core)

add_executable(button_words_tests button_core/button_words_tests.cpp)
target_link_libraries(button_words_tests PRIVATE button_core GTest::gtest_main)
add_test(NAME button_words_tests COMMAND button_words_tests)

foreach(button_test gesture_reader edge_ring power_toggle button_job
    button_health)
  add_executable(${button_test}_tests button_core/${button_test}_tests.cpp)
  target_link_libraries(${button_test}_tests PRIVATE button_core
    GTest::gtest_main)
  add_test(NAME ${button_test}_tests COMMAND ${button_test}_tests)
endforeach()

# The touch of the button over the real starter and stopper.
add_executable(button_toggle_tests composition/button_toggle_tests.cpp)
target_include_directories(button_toggle_tests PRIVATE power_core
  platform_core services ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(button_toggle_tests PRIVATE composition compose_lib
  svc_sleep button_core GTest::gtest_main)
add_test(NAME button_toggle_tests COMMAND button_toggle_tests)

# Off and on again with the button: the resume and the sleep timer.
add_executable(button_resume_tests composition/button_resume_tests.cpp)
target_include_directories(button_resume_tests PRIVATE power_core
  platform_core services ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/services)
target_link_libraries(button_resume_tests PRIVATE composition compose_lib
  svc_sleep svc_source button_core GTest::gtest_main)
add_test(NAME button_resume_tests COMMAND button_resume_tests)

# A touch that wakes the standby of the app, over the real gate.
add_executable(button_wake_tests composition/button_wake_tests.cpp)
target_include_directories(button_wake_tests PRIVATE power_core
  platform_core services ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/services)
target_link_libraries(button_wake_tests PRIVATE composition compose_lib
  svc_sleep svc_source button_core GTest::gtest_main)
add_test(NAME button_wake_tests COMMAND button_wake_tests)

# The interrupt of the BOOT button over its seam, the test as interrupt.
target_sources(boot_shell_logic PRIVATE
  ../components/boot_shell/src/idf_button_edges.cpp)
target_link_libraries(boot_shell_logic PUBLIC button_core)
add_executable(idf_button_edges_tests boot_shell/idf_button_edges_tests.cpp)
target_include_directories(idf_button_edges_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(idf_button_edges_tests PRIVATE boot_shell_logic
  GTest::gtest_main)
add_test(NAME idf_button_edges_tests COMMAND idf_button_edges_tests)

# The sound held before every restart and rejection.
target_sources(composition PRIVATE
  ../components/composition/src/late_sound_hold.cpp
  ../components/composition/src/sound_holding_boot_control.cpp)

add_executable(sound_holding_boot_control_tests
  composition/sound_holding_boot_control_tests.cpp)
target_link_libraries(sound_holding_boot_control_tests PRIVATE composition
  dsp_ports GTest::gtest_main)
add_test(NAME sound_holding_boot_control_tests
  COMMAND sound_holding_boot_control_tests)

# ---- the copy of the images while the recovery is installed ----
add_executable(image_mirror_busy_tests
  radio_shell/image_mirror_busy_tests.cpp)
target_include_directories(image_mirror_busy_tests PRIVATE radio_core
  platform_core ../components/storage_health/include)
target_link_libraries(image_mirror_busy_tests PRIVATE radio_shell_logic
  recovery_shell GTest::gtest_main)
add_test(NAME image_mirror_busy_tests COMMAND image_mirror_busy_tests)

# The unattended format of U3 while the installer holds the flash.
add_executable(fs_format_busy_tests recovery_shell/fs_format_busy_tests.cpp)
target_include_directories(fs_format_busy_tests PRIVATE platform_core
  storage_core ../components/storage_health/include)
target_link_libraries(fs_format_busy_tests PRIVATE storage_core
  recovery_shell GTest::gtest_main)
add_test(NAME fs_format_busy_tests COMMAND fs_format_busy_tests)

# ---- the saved networks while offline ----
add_executable(saved_network_scan_tests
  boot_shell/saved_network_scan_tests.cpp)
target_include_directories(saved_network_scan_tests PRIVATE boot_core)
target_link_libraries(saved_network_scan_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME saved_network_scan_tests COMMAND saved_network_scan_tests)

add_executable(wifi_station_plan_tests
  boot_shell/wifi_station_plan_tests.cpp)
target_link_libraries(wifi_station_plan_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME wifi_station_plan_tests COMMAND wifi_station_plan_tests)

add_executable(radio_quiet_gate_tests dsp_ports/radio_quiet_gate_tests.cpp)
target_link_libraries(radio_quiet_gate_tests PRIVATE dsp_ports
  GTest::gtest_main)
add_test(NAME radio_quiet_gate_tests COMMAND radio_quiet_gate_tests)

add_executable(joined_origin_report_tests
  boot_core/joined_origin_report_tests.cpp)
target_link_libraries(joined_origin_report_tests PRIVATE boot_core
  GTest::gtest_main)
add_test(NAME joined_origin_report_tests COMMAND joined_origin_report_tests)

add_executable(saved_network_join_tests
  composition/saved_network_join_tests.cpp)
target_include_directories(saved_network_join_tests PRIVATE boot_core)
target_link_libraries(saved_network_join_tests PRIVATE boot_shell_fakes
  GTest::gtest_main)
add_test(NAME saved_network_join_tests
  COMMAND saved_network_join_tests)

add_executable(mirror_decision_tests boot_core/mirror_decision_tests.cpp)
target_link_libraries(mirror_decision_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME mirror_decision_tests COMMAND mirror_decision_tests)

add_executable(marking_credential_sink_tests
  boot_core/marking_credential_sink_tests.cpp)
target_link_libraries(marking_credential_sink_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME marking_credential_sink_tests
  COMMAND marking_credential_sink_tests)

add_executable(nvs_production_newer_mark_tests
  boot_shell/nvs_production_newer_mark_tests.cpp)
target_link_libraries(nvs_production_newer_mark_tests
  PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_production_newer_mark_tests
  COMMAND nvs_production_newer_mark_tests)

add_executable(newer_safe_network_tests
  composition/newer_safe_network_tests.cpp)
target_link_libraries(newer_safe_network_tests
  PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME newer_safe_network_tests COMMAND newer_safe_network_tests)

add_executable(rollback_note_tests boot_core/rollback_note_tests.cpp)
target_link_libraries(rollback_note_tests
  PRIVATE boot_core GTest::gtest_main)
add_test(NAME rollback_note_tests COMMAND rollback_note_tests)

add_executable(nvs_rollback_seen_tests
  boot_shell/nvs_rollback_seen_tests.cpp)
target_link_libraries(nvs_rollback_seen_tests
  PRIVATE boot_shell_fakes GTest::gtest_main)
add_test(NAME nvs_rollback_seen_tests COMMAND nvs_rollback_seen_tests)

add_executable(wifi_set_busy_tests ble_maint/wifi_set_busy_tests.cpp)
target_include_directories(wifi_set_busy_tests PRIVATE platform_core
  power_core)
target_link_libraries(wifi_set_busy_tests PRIVATE ble_maint net_api
  recovery_shell GTest::gtest_main)
add_test(NAME wifi_set_busy_tests COMMAND wifi_set_busy_tests)

add_executable(password_busy_tests ble_maint/password_busy_tests.cpp)
target_include_directories(password_busy_tests PRIVATE ble_maint platform_core
  power_core)
target_link_libraries(password_busy_tests PRIVATE ble_maint recovery_shell
  GTest::gtest_main)
add_test(NAME password_busy_tests COMMAND password_busy_tests)

add_executable(safe_restart_upload_tests
  recovery_shell/safe_restart_upload_tests.cpp)
target_include_directories(safe_restart_upload_tests PRIVATE boot_core
  platform_core power_core)
target_link_libraries(safe_restart_upload_tests PRIVATE ble_maint
  recovery_shell GTest::gtest_main)
add_test(NAME safe_restart_upload_tests COMMAND safe_restart_upload_tests)

# ---- what starts with the network, as main/ composes it ----
foreach(up_test network_up_starter application_network_up)
  add_executable(${up_test}_tests main_glue/${up_test}_tests.cpp)
  target_include_directories(${up_test}_tests PRIVATE
    boot_core boot_shell ../main ../components/composition/include
    ../components/recovery_shell/include)
  target_link_libraries(${up_test}_tests PRIVATE boot_core boot_shell_fakes
    setup_ap_policy GTest::gtest_main)
  add_test(NAME ${up_test}_tests COMMAND ${up_test}_tests)
endforeach()

# ---- a network that does not start ----
foreach(stack_test stack_retry_policy application_network
    application_safe_missing health_event_loop)
  add_executable(${stack_test}_tests boot_core/${stack_test}_tests.cpp)
  target_link_libraries(${stack_test}_tests PRIVATE boot_core
    GTest::gtest_main)
  add_test(NAME ${stack_test}_tests COMMAND ${stack_test}_tests)
endforeach()

# ---- every combination of the pieces of the network start that fail ----
add_executable(stack_down_table_tests main_glue/stack_down_table_tests.cpp)
target_include_directories(stack_down_table_tests PRIVATE
  boot_core boot_shell ble_maint ble_shell ../main
  ../components/composition/include ../components/recovery_shell/include)
target_link_libraries(stack_down_table_tests PRIVATE boot_core
  boot_shell_fakes setup_ap_policy ble_shell_logic GTest::gtest_main)
add_test(NAME stack_down_table_tests COMMAND stack_down_table_tests)

# ---- USB on OTG: the pure logic (elementi/usb-otg.md, U1-U4) ----
add_library(usb_core
  ../components/usb_core/src/cable.cpp
  ../components/usb_core/src/attach_policy.cpp
  ../components/usb_core/src/line_reader.cpp
  ../components/usb_core/src/reset_signals.cpp
  ../components/usb_core/src/download_request.cpp
  ../components/usb_core/src/usb_words.cpp
  ../components/usb_core/src/usb_health.cpp
  ../components/usb_core/src/link_keeper.cpp
  ../components/usb_core/src/deferred_download.cpp
  ../components/usb_core/src/quiet_download.cpp
  ../components/usb_core/src/serial_session.cpp
  ../components/usb_core/src/usb_upkeep.cpp
  ../components/usb_core/src/busy_flash_gate.cpp)
target_include_directories(usb_core PUBLIC ../components/usb_core/include)
target_link_libraries(usb_core PUBLIC core boot_core power_core)

foreach(usb_test usb_cable attach_policy line_reader reset_signals
    download_request usb_health usb_config link_keeper serial_session
    quiet_download usb_upkeep busy_flash_gate)
  add_executable(${usb_test}_tests usb_core/${usb_test}_tests.cpp)
  target_link_libraries(${usb_test}_tests PRIVATE usb_core GTest::gtest_main)
  add_test(NAME ${usb_test}_tests COMMAND ${usb_test}_tests)
endforeach()
# The configuration of esp_tinyusb is pinned in the defaults of the build.
target_compile_definitions(usb_config_tests PRIVATE
  DIGIRADIO_SDKCONFIG_DEFAULTS="${CMAKE_CURRENT_SOURCE_DIR}/../sdkconfig.defaults")

add_executable(ble_window_policy_tests ble_maint/ble_window_policy_tests.cpp)
target_include_directories(ble_window_policy_tests PRIVATE ble_maint)
target_link_libraries(ble_window_policy_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME ble_window_policy_tests COMMAND ble_window_policy_tests)

add_executable(sampled_ble_window_tests ble_maint/sampled_ble_window_tests.cpp)
target_include_directories(sampled_ble_window_tests PRIVATE ble_maint)
target_link_libraries(sampled_ble_window_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME sampled_ble_window_tests COMMAND sampled_ble_window_tests)

add_executable(ble_service_window_tests
  ble_maint/ble_service_window_tests.cpp)
target_include_directories(ble_service_window_tests PRIVATE ble_maint)
target_link_libraries(ble_service_window_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME ble_service_window_tests COMMAND ble_service_window_tests)

add_executable(ble_service_closed_start_tests
  ble_maint/ble_service_closed_start_tests.cpp)
target_include_directories(ble_service_closed_start_tests PRIVATE ble_maint)
target_link_libraries(ble_service_closed_start_tests PRIVATE ble_maint
  GTest::gtest_main)
add_test(NAME ble_service_closed_start_tests
  COMMAND ble_service_closed_start_tests)
