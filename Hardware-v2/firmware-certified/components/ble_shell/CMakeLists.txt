idf_component_register(
    SRCS
        "src/idf_password_hasher.cpp"
        "src/idf_srp_math.cpp"
        "src/idf_random_source.cpp"
        "src/idf_wide_clock.cpp"
        "src/idf_ble_transport.cpp"
        "src/nvs_password_store.cpp"
    INCLUDE_DIRS "include"
    REQUIRES ble_maint boot_core boot_shell mbedtls protocomm esp_hw_support esp_timer esp_event bt commands)
