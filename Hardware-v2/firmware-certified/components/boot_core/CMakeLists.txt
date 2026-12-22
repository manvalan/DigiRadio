idf_component_register(SRCS "src/safe_image_scanner.cpp" "src/slot_info.cpp" "src/ota_target_selector.cpp" "src/ota_session.cpp" "src/self_test_report.cpp" "src/boot_confirm_policy.cpp" "src/heartbeat_monitor.cpp" "src/boot_loop_guard.cpp" "src/recovery_button_timeline.cpp" "src/reset_reason.cpp" "src/wifi_credentials.cpp" "src/wifi_credential_record.cpp" "src/fallback_credential_source.cpp" "src/secret.cpp" "src/reconnect_policy.cpp" "src/roam_policy.cpp" "src/roaming_service.cpp" "src/periodic_compose.cpp" "src/ota_activity_sink.cpp" "src/ble_status.cpp" "src/bt_status.cpp" "src/bt_health_section.cpp" "src/json_writer.cpp" "src/health_render.cpp" "src/health_sections.cpp" "src/group_health_section.cpp" "src/ota_endpoint.cpp" "src/recovery_endpoint.cpp" "src/health_endpoint.cpp" "src/endpoint_response.cpp" "src/safe_slot.cpp" "src/confirm_cycle.cpp"
        "src/analog_on_window.cpp"
        "src/confirm_consent.cpp"
        "src/ram_confirm_consent.cpp"
        "src/consent_endpoint.cpp"
        "src/confirm_progress.cpp"
        "src/confirm_section.cpp" "src/stability_record.cpp" "src/safe_return_status.cpp" "src/recovery_section.cpp" "src/application.cpp" "src/credential_presence.cpp" "src/network_stack_status.cpp" "src/no_credentials_policy.cpp" "src/app_identity.cpp" "src/wifi_status.cpp" "src/section_value.cpp" INCLUDE_DIRS "include" REQUIRES core)
