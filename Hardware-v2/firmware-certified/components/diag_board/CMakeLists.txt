idf_component_register(SRCS "src/analog_gate_check.cpp"
    "src/battery_check.cpp" "src/charger_observers.cpp"
    "src/bus_error_detail.cpp" "src/hex_reading.cpp" "src/charger_check.cpp"
    "src/gauge_check.cpp"
    "src/flash_u3_check.cpp"
    "src/eui64_check.cpp"
    "src/identity_probe.cpp"
    "src/u3_watch.cpp"
    INCLUDE_DIRS "include" REQUIRES diag_core platform_core power_core storage_core)
