idf_component_register(
    SRCS
        "src/ota_subtypes.cpp"
        "src/reset_cause.cpp"
        "src/idf_slot_table.cpp"
        "src/idf_ota_sink.cpp"
        "src/idf_boot_control.cpp"
        "src/nvs_reset_history.cpp"
        "src/idf_boot_button.cpp"
        "src/idf_ota_api.cpp"
        "src/idf_nvs_api.cpp"
        "src/idf_reset_api.cpp"
        "src/idf_gpio_api.cpp"
        "src/idf_restart_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES boot_core esp_partition app_update nvs_flash driver esp_system
             freertos)
