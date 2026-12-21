idf_component_register(
    SRCS
        "src/radio_clock.cpp" "src/radio_delay.cpp"
        "src/store_flash_reader.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core boot_shell)
