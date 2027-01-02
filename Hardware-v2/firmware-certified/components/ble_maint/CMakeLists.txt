# Built only in the BLE trial image (cmake/TrialBle.cmake).
set(ble_trial_srcs)
if(DIGIRADIO_TRIAL_BLE)
    list(APPEND ble_trial_srcs "src/ble_trial_mode.cpp" "src/ble_trial_switch.cpp" "src/ephemeral_record.cpp" "src/trial_password_store.cpp" "src/ble_trial_endpoint.cpp")
endif()
idf_component_register(SRCS ${ble_trial_srcs} "src/maintenance_password.cpp" "src/password_record.cpp" "src/password_set_policy.cpp" "src/brute_force_guard.cpp" "src/advertising_policy.cpp" "src/ble_command_filter.cpp" "src/wifi_set_request.cpp" "src/flat_json.cpp" "src/constant_time.cpp" "src/hash_password_check.cpp" "src/password_record_factory.cpp" "src/password_request.cpp" "src/password_answer.cpp" "src/physical_presence.cpp" "src/ble_command_router.cpp" "src/wifi_set_endpoint.cpp" "src/error_response.cpp" "src/ble_service.cpp" "src/check_schedule.cpp" "src/session_gate.cpp" "src/ble_password_endpoint.cpp" "src/compact_status.cpp" "src/compact_status_endpoint.cpp" "src/record_health_section.cpp" "src/device_name.cpp" "src/board_password_writer.cpp" "src/stored_ways_in.cpp" "src/access_health_section.cpp" INCLUDE_DIRS "include" REQUIRES boot_core commands core)
