idf_component_register(SRCS "src/diag_check.cpp" "src/diag_registry.cpp"
    "src/self_test_with_peripherals.cpp"
    INCLUDE_DIRS "include" REQUIRES platform_core boot_core)
