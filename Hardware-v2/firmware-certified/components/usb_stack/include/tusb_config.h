// uses-cert: stamp-file GOLD 82E9-EBD3-A51C-82E7
/// @file
/// Configuration of TinyUSB for the radio: device only, one serial port
/// (CDC ACM), full speed by default. TinyUSB includes this file by name
/// from every one of its sources, so it is C and holds macros only.
#ifndef DIGIRADIO_TUSB_CONFIG_H
#define DIGIRADIO_TUSB_CONFIG_H

#include "usb_stack_constants.h"

// The chip and the RTOS: the ESP32-S31 under the FreeRTOS of ESP-IDF.
#define CFG_TUSB_MCU OPT_MCU_ESP32S31
#define CFG_TUSB_OS OPT_OS_FREERTOS
// The firmware has no log: TinyUSB writes none either.
#define CFG_TUSB_DEBUG 0

// Device on the OTG core, never host.
#define CFG_TUD_ENABLED 1
#define CFG_TUH_ENABLED 0
#define BOARD_TUD_RHPORT DIGIRADIO_USB_DEVICE_RHPORT
#define CFG_TUD_MAX_SPEED DIGIRADIO_USB_DEVICE_MAX_SPEED

// One serial port and no other class.
#define CFG_TUD_CDC DIGIRADIO_USB_CDC_PORTS
#define CFG_TUD_MSC 0
#define CFG_TUD_HID 0
#define CFG_TUD_MIDI 0
#define CFG_TUD_VENDOR 0
#define CFG_TUD_CDC_RX_BUFSIZE DIGIRADIO_USB_CDC_RX_FIFO_BYTES
#define CFG_TUD_CDC_TX_BUFSIZE DIGIRADIO_USB_CDC_TX_FIFO_BYTES
// A bulk endpoint as large as the speed allows (64 bytes at full speed).
#define CFG_TUD_CDC_EP_BUFSIZE TUD_EPSIZE_BULK_MAX

#endif  // DIGIRADIO_TUSB_CONFIG_H
