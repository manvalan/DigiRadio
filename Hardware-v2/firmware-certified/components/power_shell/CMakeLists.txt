idf_component_register(SRCS "src/nvs_analog_preference.cpp"
        "src/nvs_battery_fitment.cpp"
        "src/idf_core_temperature.cpp"
        "src/nvs_shutdown_record.cpp"
        "src/idf_power_off.cpp"
    INCLUDE_DIRS "include"
    REQUIRES power_core boot_shell esp_driver_tsens esp_hw_support)
