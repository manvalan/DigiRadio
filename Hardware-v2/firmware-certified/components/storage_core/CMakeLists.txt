idf_component_register(SRCS "src/jedec_id.cpp" "src/eui64.cpp"
        "src/write_plan.cpp"
        "src/crc32.cpp" "src/image_verifier.cpp"
        "src/spi_nor_flash.cpp"
        "src/eeprom24.cpp" "src/fs_mount.cpp" "src/fs_blank.cpp"
        "src/flash_bring_up.cpp" "src/u3_prober.cpp"
        "src/file_name.cpp" "src/file_store.cpp"
        "src/format_slot.cpp" "src/fs_service.cpp"
    INCLUDE_DIRS "include" REQUIRES platform_core core)
