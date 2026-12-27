# Adapter between the radio health and the health card of boot_core.
idf_component_register(
    SRCS "src/health_member.cpp" "src/store_member.cpp"
         "src/xtal_member.cpp"
         "src/radio_health_section.cpp"
         "src/mirrored_health.cpp"
         "src/radio_health_bridge.cpp"
         "src/rds_health_section.cpp" "src/scan_health_section.cpp"
         "src/slide_health_section.cpp" "src/radio_extra_parts.cpp"
    INCLUDE_DIRS "include"
    REQUIRES boot_core radio_core)
