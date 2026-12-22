# Shell of the access point: the order of the driver calls behind the port of
# setup_ap, and the driver calls of the access point and of the scan. No
# decision on when to open lives here.
idf_component_register(
    SRCS
        "src/soft_access_point.cpp"
        "src/idf_soft_ap_api.cpp"
        "src/idf_scan_driver.cpp"
    INCLUDE_DIRS "include"
    REQUIRES setup_ap boot_shell net_api core boot_core esp_wifi esp_netif)
