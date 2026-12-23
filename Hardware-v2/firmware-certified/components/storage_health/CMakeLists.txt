# The filesystem of storage_core as health, diag and the HTTP port see it.
idf_component_register(
    SRCS "src/fs_health_section.cpp" "src/fs_diag_check.cpp"
        "src/fs_control.cpp" "src/fs_task_gauges.cpp"
    INCLUDE_DIRS "include"
    REQUIRES boot_core diag_core net_api storage_core core)
