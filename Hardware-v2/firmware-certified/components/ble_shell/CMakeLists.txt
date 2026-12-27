idf_component_register(
    SRCS
        "src/idf_password_hasher.cpp"
        "src/idf_srp_math.cpp"
        "src/idf_random_source.cpp"
        "src/idf_ble_transport.cpp"
        "src/idf_protocomm_api.cpp"
        "src/protocomm_link.cpp"
        "src/nvs_password_store.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core ble_maint boot_core boot_shell mbedtls protocomm esp_hw_support esp_event bt commands)
