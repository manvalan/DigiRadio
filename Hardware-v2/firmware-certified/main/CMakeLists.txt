idf_component_register(
    SRCS
        "app_main.cpp"
        "wiring.cpp"
        "board_password_stores.cpp"
    INCLUDE_DIRS "."
    REQUIRES core boot_core boot_shell ble_maint ble_shell commands)
