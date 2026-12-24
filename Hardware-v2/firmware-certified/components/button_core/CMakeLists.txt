idf_component_register(SRCS "src/button_words.cpp" "src/edge_ring.cpp"
    "src/gesture_reader.cpp"
    "src/power_toggle.cpp"
    INCLUDE_DIRS "include" REQUIRES core boot_core net_api power_core platform_core)
