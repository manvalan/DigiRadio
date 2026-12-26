idf_component_register(SRCS "src/nvs_analog_preference.cpp"
        "src/nvs_battery_fitment.cpp"
        "src/nvs_full_charge.cpp"
        "src/idf_core_temperature.cpp"
        "src/idf_die_calibration.cpp"
        "src/nvs_shutdown_trace.cpp"
    INCLUDE_DIRS "include" REQUIRES power_core boot_shell esp_driver_tsens
        efuse)
