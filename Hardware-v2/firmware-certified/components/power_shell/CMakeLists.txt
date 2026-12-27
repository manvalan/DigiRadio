idf_component_register(SRCS "src/nvs_analog_preference.cpp"
        "src/nvs_battery_fitment.cpp"
        "src/nvs_full_charge.cpp"
        "src/idf_core_temperature.cpp"
        "src/idf_chip_sleep.cpp" "src/nvs_retained_sleep.cpp"
    INCLUDE_DIRS "include" REQUIRES power_core boot_shell esp_driver_tsens esp_driver_gpio)
