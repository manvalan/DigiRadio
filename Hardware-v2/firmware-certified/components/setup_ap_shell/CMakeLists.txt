# Shell of the access point: the order of the driver calls behind the port of
# setup_ap. No decision on when to open lives here.
idf_component_register(
    SRCS
        "src/soft_access_point.cpp"
    INCLUDE_DIRS "include"
    REQUIRES setup_ap boot_shell)
