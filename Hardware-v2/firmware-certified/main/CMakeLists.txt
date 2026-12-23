idf_component_register(
    SRCS
        "app_main.cpp"
        "wiring.cpp"
        "platform_side.cpp"
        "radio_wiring.cpp"
        "audio_wiring.cpp"
        "services_wiring.cpp"
        "listener_wiring.cpp"
        "diag_wiring.cpp"
        "bt_wiring.cpp"
        "api_wiring.cpp"
        "fs_wiring.cpp"
    INCLUDE_DIRS "."
    REQUIRES core boot_core boot_shell ble_maint ble_shell commands diag_core composition platform_core platform_shell diag_board analog_views radio_shell radio_health dsp_core dsp_shell dsp_ports bt1058 net_api net_shell diag_api power_core power_shell storage_core storage_shell storage_health services services_shell services_compose)
