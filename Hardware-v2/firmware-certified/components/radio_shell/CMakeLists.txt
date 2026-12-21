idf_component_register(
    SRCS
        "src/radio_clock.cpp" "src/radio_delay.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core boot_shell)
