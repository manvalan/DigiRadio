idf_component_register(SRCS "src/esp_sha256.cpp" "src/idf_slot_flash.cpp"
        "src/psram_image.cpp" "src/psram_backup.cpp" "src/https_image_fetch.cpp"
        "src/slot_claim.cpp" "src/claiming_ota_sink.cpp"
        "src/install_lock.cpp" "src/flash_busy_state.cpp"
        "src/nvs_install_record.cpp"
        "src/idf_recovery_flash_api.cpp" "src/idf_hash_api.cpp"
        "src/idf_heap_api.cpp" "src/board_install_facts.cpp"
        "src/recovery_job.cpp" "src/recovery_periodic.cpp"
        "src/health_install_report.cpp"
        INCLUDE_DIRS "include"
        REQUIRES core boot_core boot_shell recovery_core platform_core
            power_core net_api net_shell mbedtls
        PRIV_REQUIRES esp_partition app_update heap)
