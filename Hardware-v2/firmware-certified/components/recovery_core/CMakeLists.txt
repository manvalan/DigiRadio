idf_component_register(SRCS "src/digest_hex.cpp" "src/image_url.cpp"
        "src/image_version.cpp" "src/app_image.cpp"
        "src/recovery_entry.cpp" "src/install_preconditions.cpp"
        "src/recovery_target.cpp" "src/image_check.cpp"
        "src/slot_image_writer.cpp" "src/install_journal.cpp"
        "src/install_gate.cpp" "src/recovery_installer.cpp"
        "src/interrupted_slot.cpp" "src/slot_preservation.cpp"
        "src/install_timer.cpp"
        INCLUDE_DIRS "include" REQUIRES core boot_core)
