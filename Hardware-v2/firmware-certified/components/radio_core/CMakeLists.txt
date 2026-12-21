idf_component_register(
    SRCS "src/si_command.cpp" "src/si_reply.cpp" "src/si_read.cpp"
         "src/cts_waiter.cpp" "src/si_transport.cpp"
         "src/image_verifier.cpp" "src/store_image_source.cpp"
         "src/image_store_header.cpp" "src/image_crc32.cpp"
    INCLUDE_DIRS "include"
    REQUIRES platform_core)
