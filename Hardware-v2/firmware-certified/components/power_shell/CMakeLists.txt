idf_component_register(SRCS "src/nvs_analog_preference.cpp"
        "src/nvs_battery_fitment.cpp"
    INCLUDE_DIRS "include" REQUIRES power_core boot_shell)
