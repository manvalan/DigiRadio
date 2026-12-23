# Access point of the production firmware: when it opens and closes, and the
# ports of its web page. Pure logic, also built by the host tests.
idf_component_register(
    SRCS
        "src/ap_ssid.cpp"
        "src/ap_passphrase.cpp"
        "src/access_point_policy.cpp"
        "src/ap_state_cell.cpp"
        "src/dormant_periodic.cpp"
        "src/board_ap_config.cpp"
        "src/access_point_controller.cpp"
        "src/setup_ap_section.cpp"
        "src/rank_networks.cpp"
        "src/wifi_scan_adapter.cpp"
        "src/wifi_setup_adapter.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core boot_core net_api)
