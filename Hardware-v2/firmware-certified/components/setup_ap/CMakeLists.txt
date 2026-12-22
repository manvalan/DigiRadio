# Access point of the production firmware: when it opens and closes. Pure
# logic, also built by the host tests.
idf_component_register(
    SRCS
        "src/ap_ssid.cpp"
        "src/ap_passphrase.cpp"
        "src/access_point_policy.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core boot_core)
