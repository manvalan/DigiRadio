idf_component_register(SRCS "src/error_mapping.cpp" "src/idf_gpio_pin.cpp"
    "src/idf_i2c_bus.cpp" "src/idf_spi_device.cpp" "src/idf_uart.cpp"
    "src/idf_uart_lines.cpp" "src/idf_spi_host_api.cpp"
    INCLUDE_DIRS "include"
    REQUIRES platform_core esp_driver_gpio esp_driver_i2c esp_driver_spi
    esp_driver_uart)
