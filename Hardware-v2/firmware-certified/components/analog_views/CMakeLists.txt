# Read-only views of the analog gate for the ports of other chapters.
idf_component_register(SRCS "src/analog_gate_view.cpp"
    INCLUDE_DIRS "include"
    REQUIRES platform_core boot_core services dsp_core)
