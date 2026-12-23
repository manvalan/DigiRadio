# Shell of the access point: the order of the driver calls behind the port of
# setup_ap, and the driver calls of the access point and of the scan. No
# decision on when to open lives here. The adapter of the port of net_shell
# tells the pages whether the access point is open.
idf_component_register(
    SRCS
        "src/soft_access_point.cpp"
        "src/idf_soft_ap_api.cpp"
        "src/radio_scanner.cpp"
        "src/idf_scan_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES setup_ap boot_shell net_api net_shell core boot_core esp_wifi
        esp_netif esp_event)
