idf_component_register(SRCS "src/app_identity_cache.cpp" "src/bt_check.cpp" "src/board_diag_source.cpp"
    "src/chip_identity_source.cpp"
    "src/idf_running_image.cpp" "src/idf_sta_mac.cpp"
    "src/late_analog_control.cpp" "src/late_restart_quiet.cpp"
    "src/battery_update_power.cpp" "src/mdns_periodic.cpp"
    "src/late_i2c_bus.cpp" "src/late_tuner_control.cpp"
    "src/late_radio_scan.cpp"
    "src/safe_network_status_adapter.cpp"
    "src/site_read_job.cpp" "src/site_read_periodic.cpp"
    "src/site_read_schedule.cpp"
    "src/radio_ports.cpp"
    "src/no_stored_profile.cpp"
    "src/not_composed_endpoint.cpp" "src/peripheral_diagnostics.cpp"
    "src/platform_steps.cpp" "src/power_side.cpp" "src/step_check.cpp"
    "src/battery_cutoff.cpp" "src/listen_starter.cpp"
    INCLUDE_DIRS "include"
    REQUIRES boot_core commands diag_api diag_core net_api net_shell radio_core
        platform_core power_core storage_core services
    PRIV_REQUIRES esp_app_format esp_hw_support)
