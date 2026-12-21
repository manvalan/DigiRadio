# Adapter between the radio health and the health card of boot_core.
idf_component_register(
    SRCS "src/health_member.cpp" "src/health_with_radio.cpp"
         "src/store_member.cpp"
    INCLUDE_DIRS "include"
    REQUIRES boot_core radio_core)
