idf_component_register(SRCS "src/delay_ticks.cpp" "src/idf_yield.cpp"
    "src/idf_clock.cpp" "src/posix_file_io.cpp" "src/posix_paths.cpp"
    "src/posix_temp_file.cpp"
    "src/external_flash_attach.cpp" "src/idf_esp_flash_api.cpp"
    "src/esp_flash_identity.cpp"
    "src/littlefs_volume.cpp" "src/idf_littlefs_api.cpp"
    "src/idf_u3_pads.cpp" "src/idf_u3_bit_bang.cpp"
    "src/monitor_heartbeat.cpp" "src/fs_task_plan.cpp"
    "src/freertos_fs_queue.cpp" "src/bit_bang_flash_io.cpp"
    "src/u3_block_ops.cpp" "src/bit_bang_flash_attach.cpp"
    "src/u3_block_device.cpp" "src/idf_littlefs_blockdev_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES storage_core core platform_core boot_core boot_shell
        freertos esp_timer
        spi_flash esp_rom esp_partition esp_driver_spi esp_driver_gpio
        esp_littlefs esp_blockdev)
