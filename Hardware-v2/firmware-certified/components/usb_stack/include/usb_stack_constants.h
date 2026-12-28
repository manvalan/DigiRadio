// uses-cert: stamp-file GOLD 8961-7490-65BB-A13A
/// @file
/// Values of the TinyUSB configuration of the radio. This file holds
/// values only, so that every number has one name. It is C: the TinyUSB
/// sources read it through tusb_config.h.
#ifndef DIGIRADIO_USB_STACK_CONSTANTS_H
#define DIGIRADIO_USB_STACK_CONSTANTS_H

/// Root port of the device: the only DWC2 core of the ESP32-S31, the
/// OTG HS one on the UTMI PHY (pads 40/41 of the module).
#define DIGIRADIO_USB_DEVICE_RHPORT 0

/// Highest speed of the device. Full speed (12 Mbit/s) by default: the
/// core forces it on the HS PHY and no chirp happens; high speed only
/// after a measure on board 2 allows it (usb-otg.md, level 2).
#define DIGIRADIO_USB_DEVICE_MAX_SPEED OPT_MODE_FULL_SPEED

/// Serial ports (CDC ACM) the device shows: one.
#define DIGIRADIO_USB_CDC_PORTS 1

/// Bytes of the receive FIFO of the serial port: eight full-speed bulk
/// packets, more than the longest command line.
#define DIGIRADIO_USB_CDC_RX_FIFO_BYTES 512

/// Bytes of the transmit FIFO of the serial port: eight full-speed bulk
/// packets, more than the longest answer line.
#define DIGIRADIO_USB_CDC_TX_FIFO_BYTES 512

#endif  // DIGIRADIO_USB_STACK_CONSTANTS_H
