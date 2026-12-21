idf_component_register(
    SRCS
        "src/radio_clock.cpp"
    INCLUDE_DIRS "include"
    REQUIRES radio_core boot_shell)
