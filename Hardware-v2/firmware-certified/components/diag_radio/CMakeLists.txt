# Checks of the radio and of its image store, over the published health.
idf_component_register(
    SRCS "src/late_radio_health.cpp" "src/radio_check.cpp"
         "src/si4684_store_check.cpp" "src/radio_checks.cpp"
    INCLUDE_DIRS "include"
    REQUIRES core diag_core diag_board radio_core radio_health)
