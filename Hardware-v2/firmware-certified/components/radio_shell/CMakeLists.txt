idf_component_register(
    SRCS
        "src/radio_clock.cpp" "src/radio_delay.cpp"
        "src/heartbeat_alive.cpp"
        "src/mailbox_slots.cpp" "src/radio_mailbox.cpp"
        "src/radio_task.cpp"
        "src/idf_radio_signals.cpp"
        "src/store_flash_reader.cpp"
        "src/idf_flash_chip_api.cpp"
        "src/idf_rtos_tick_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core radio_api boot_core boot_shell spi_flash freertos)
