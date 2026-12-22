idf_component_register(
    SRCS
        "src/rank_networks.cpp"
        "src/wifi_scan_adapter.cpp"
        "src/wifi_setup_adapter.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core boot_core net_api)
