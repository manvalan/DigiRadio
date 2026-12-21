idf_component_register(
    SRCS
        "src/radio_clock.cpp" "src/radio_delay.cpp"
        "src/heartbeat_alive.cpp"
        "src/store_flash_reader.cpp"
        "src/idf_flash_chip_api.cpp"
        "src/idf_rtos_tick_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core boot_core boot_shell spi_flash freertos)
