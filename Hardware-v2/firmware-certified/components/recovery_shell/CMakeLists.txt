idf_component_register(SRCS "src/esp_sha256.cpp" "src/idf_slot_flash.cpp"
        "src/psram_image.cpp" "src/https_image_fetch.cpp"
        "src/slot_claim.cpp" "src/claiming_ota_sink.cpp"
        "src/install_lock.cpp" "src/nvs_install_record.cpp"
        "src/idf_recovery_flash_api.cpp" "src/idf_hash_api.cpp"
        "src/idf_heap_api.cpp"
        INCLUDE_DIRS "include"
        REQUIRES core boot_core boot_shell recovery_core platform_core
            mbedtls
        PRIV_REQUIRES esp_partition app_update heap)
