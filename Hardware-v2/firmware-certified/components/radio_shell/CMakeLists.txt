idf_component_register(
    SRCS
        "src/radio_delay.cpp"
        "src/heartbeat_alive.cpp"
        "src/mailbox_slots.cpp" "src/radio_mailbox.cpp"
        "src/radio_task.cpp"
        "src/epoch_spi_device.cpp"
        "src/radio_parts_board.cpp" "src/radio_stack.cpp"
        "src/idf_radio_signals.cpp" "src/idf_radio_spi.cpp"
        "src/store_flash_reader.cpp"
        "src/idf_flash_chip_api.cpp"
        "src/idf_rtos_tick_api.cpp"
        "src/nvs_af_settings_store.cpp" "src/nvs_antenna_store.cpp" "src/nvs_xtal_store.cpp" "src/eeprom_xtal_record.cpp"
        "src/slide_memory_psram.cpp" "src/idf_psram_heap.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core radio_api boot_core boot_shell platform_core
        platform_shell storage_core esp_driver_gpio esp_driver_spi spi_flash
        freertos)
