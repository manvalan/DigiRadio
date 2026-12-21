idf_component_register(SRCS "src/delay_ticks.cpp" "src/idf_yield.cpp"
    "src/idf_clock.cpp"
    INCLUDE_DIRS "include"
    REQUIRES storage_core freertos esp_timer)
