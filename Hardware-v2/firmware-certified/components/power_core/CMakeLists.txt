idf_component_register(SRCS "src/charge_limit.cpp" "src/bq25896.cpp"
        "src/bq25896_io.cpp" "src/charge_keeper.cpp"
        "src/charger_status.cpp" "src/fault_hold.cpp" "src/max17048.cpp"
        "src/max17048_register_io.cpp" "src/power_alert.cpp"
        "src/power_monitor.cpp" "src/power_snapshot.cpp"
        "src/power_health.cpp" "src/ota_power_guard.cpp"
        "src/power_boot.cpp" "src/analog_control.cpp"
        "src/analog_auto_policy.cpp"
    INCLUDE_DIRS "include" REQUIRES platform_core boot_core)
