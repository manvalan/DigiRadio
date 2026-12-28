idf_component_register(SRCS "src/cable.cpp" "src/attach_policy.cpp"
    "src/line_reader.cpp" "src/reset_signals.cpp" "src/download_request.cpp"
    "src/usb_words.cpp" "src/usb_health.cpp"
    INCLUDE_DIRS "include" REQUIRES core boot_core power_core)
