idf_component_register(
    SRCS
        "src/radio_delay.cpp"
        "src/heartbeat_alive.cpp"
        "src/mailbox_slots.cpp" "src/radio_mailbox.cpp"
        "src/radio_task.cpp"
        "src/radio_parts_board.cpp" "src/radio_stack.cpp"
        "src/idf_radio_signals.cpp"
        "src/store_flash_reader.cpp"
        "src/u3_image_file.cpp" "src/image_mirror.cpp"
        "src/idf_flash_chip_api.cpp"
        "src/idf_rtos_tick_api.cpp"
        "src/nvs_af_settings_store.cpp" "src/nvs_antenna_store.cpp" "src/nvs_xtal_store.cpp" "src/nvs_varactor_store.cpp" "src/record_state_of.cpp" "src/eeprom_xtal_record.cpp"
        "src/slide_memory_psram.cpp" "src/idf_psram_heap.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core radio_api boot_core boot_shell platform_core
        platform_shell storage_core esp_driver_gpio spi_flash
        freertos)
