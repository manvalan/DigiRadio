idf_component_register(
    SRCS "src/si_command.cpp" "src/si_reply.cpp" "src/si_read.cpp"
         "src/cts_waiter.cpp" "src/si_transport.cpp"
         "src/image_verifier.cpp" "src/store_image_source.cpp"
         "src/image_store_header.cpp" "src/image_crc32.cpp"
         "src/command_bytes.cpp" "src/reply_bytes.cpp"
         "src/fm_frequency.cpp" "src/fm_command.cpp" "src/fm_signal.cpp"
         "src/dab_channel.cpp" "src/dab_command.cpp" "src/dab_signal.cpp"
         "src/dab_service_list.cpp" "src/boot_state.cpp"
         "src/boot_deadline.cpp" "src/image_streamer.cpp"
         "src/boot_parts.cpp" "src/boot_loader.cpp"
         "src/boot_sequence.cpp" "src/running_application.cpp"
    INCLUDE_DIRS "include"
    REQUIRES platform_core)
