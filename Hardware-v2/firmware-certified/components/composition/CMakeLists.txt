idf_component_register(SRCS "src/app_identity_cache.cpp" "src/board_diag_source.cpp"
    "src/idf_running_image.cpp" "src/late_analog_control.cpp"
    "src/late_i2c_bus.cpp"
    "src/not_composed_endpoint.cpp" "src/peripheral_diagnostics.cpp"
    "src/platform_steps.cpp" "src/power_side.cpp" "src/step_check.cpp"
    INCLUDE_DIRS "include"
    REQUIRES boot_core commands diag_api diag_core net_api platform_core power_core storage_core
    PRIV_REQUIRES esp_app_format)
