idf_component_register(
    SRCS
        "app_main.cpp"
        "wiring.cpp"
        "radio_side.cpp"
    INCLUDE_DIRS "."
    REQUIRES core boot_core boot_shell ble_maint ble_shell commands
        platform_core platform_shell radio_core radio_shell radio_health
        radio_api net_api storage_core storage_shell)
