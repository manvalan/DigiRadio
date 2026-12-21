idf_component_register(
    SRCS "src/si_command.cpp" "src/si_reply.cpp" "src/si_read.cpp"
         "src/cts_waiter.cpp"
    INCLUDE_DIRS "include"
    REQUIRES platform_core)
