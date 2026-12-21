idf_component_register(SRCS "src/error_mapping.cpp" "src/idf_uart_lines.cpp"
    INCLUDE_DIRS "include"
    REQUIRES platform_core esp_driver_gpio esp_driver_uart)
