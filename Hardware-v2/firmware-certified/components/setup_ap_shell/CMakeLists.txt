idf_component_register(
    SRCS
        "src/idf_scan_driver.cpp"
    INCLUDE_DIRS "include"
    REQUIRES setup_ap net_api core esp_wifi)
