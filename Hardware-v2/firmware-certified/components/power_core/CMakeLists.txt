idf_component_register(SRCS "src/charge_limit.cpp" "src/bq25896.cpp"
        "src/charger_status.cpp" "src/max17048.cpp"
    INCLUDE_DIRS "include" REQUIRES platform_core)
