# The USB on OTG over esp_tinyusb (third_party/esp-usb): the link, the
# serial port, the restart into the ROM download and the USB task.
idf_component_register(SRCS "src/tiny_usb_link.cpp" "src/cdc_serial.cpp"
    "src/rom_download_reboot.cpp" "src/usb_task.cpp"
    "src/usb_reset_guard.cpp" "src/chip_revision.cpp"
    INCLUDE_DIRS "include"
    REQUIRES usb_core core boot_core boot_shell
    PRIV_REQUIRES esp_tinyusb esp_rom esp_system soc hal freertos)
