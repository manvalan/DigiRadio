idf_component_register(SRCS "src/platform_core.cpp" "src/probe_request.cpp"
    "src/pin_probe.cpp" "src/power_rails.cpp" "src/analog_gate.cpp"
    "src/gate_record.cpp" "src/analog_pins.cpp" "src/uart_lines.cpp"
    "src/spi_session.cpp" "src/shared_spi_bus.cpp"
    INCLUDE_DIRS "include" REQUIRES core boot_core)
