idf_component_register(SRCS "src/peripheral_checks.cpp" "src/boot_checks.cpp" "src/board_trial_progress.cpp"
    INCLUDE_DIRS "include" REQUIRES diag_core net_api)
