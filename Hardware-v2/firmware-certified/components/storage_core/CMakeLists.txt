idf_component_register(SRCS "src/jedec_id.cpp" "src/eui64.cpp"
        "src/write_plan.cpp"
        "src/crc32.cpp" "src/image_verifier.cpp"
        "src/spi_nor_flash.cpp"
        "src/eeprom24.cpp" "src/fs_mount.cpp"
    INCLUDE_DIRS "include" REQUIRES platform_core core)
