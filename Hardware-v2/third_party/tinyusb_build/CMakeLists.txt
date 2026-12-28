# TinyUSB (submodule ../tinyusb, pinned in pins.txt) as an ESP-IDF
# component. It lives here, outside firmware-certified/, because what it
# compiles is not our code. Its configuration is ours: tusb_config.h in
# the certified component usb_stack. Only the sources that configuration
# needs are compiled: the device core, the serial class (CDC ACM) and the
# DWC2 driver of the ESP32-S31.
set(tusb_src "${CMAKE_CURRENT_LIST_DIR}/../tinyusb/src")
get_filename_component(tusb_src "${tusb_src}" ABSOLUTE)
idf_component_register(
    SRCS "${tusb_src}/tusb.c" "${tusb_src}/common/tusb_fifo.c"
        "${tusb_src}/device/usbd.c"
        "${tusb_src}/class/cdc/cdc_device.c"
        "${tusb_src}/portable/synopsys/dwc2/dcd_dwc2.c"
        "${tusb_src}/portable/synopsys/dwc2/dwc2_common.c"
    INCLUDE_DIRS "${tusb_src}"
    REQUIRES usb_stack freertos esp_hw_support
    PRIV_REQUIRES esp_mm soc)
