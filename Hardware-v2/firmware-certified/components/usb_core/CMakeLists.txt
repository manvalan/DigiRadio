idf_component_register(SRCS "src/cable.cpp" "src/attach_policy.cpp"
    "src/line_reader.cpp" "src/reset_signals.cpp" "src/download_request.cpp"
    "src/usb_words.cpp" "src/usb_health.cpp" "src/link_keeper.cpp"
    "src/deferred_download.cpp" "src/quiet_download.cpp"
    "src/serial_session.cpp" "src/usb_upkeep.cpp" "src/busy_flash_gate.cpp"
    INCLUDE_DIRS "include" REQUIRES core boot_core power_core)
