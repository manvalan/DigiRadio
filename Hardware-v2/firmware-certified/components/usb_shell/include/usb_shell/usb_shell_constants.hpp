// uses-cert: stamp-file GOLD 51EB-F94B-87AA-E9F3
/// @file
/// Values of the USB side on ESP-IDF. This file holds values only, so
/// that every number has one name.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace usb_shell {

/// Name of the USB task: it follows the cable, publishes the health card
/// and makes the ROM download.
constexpr char kUsbTaskName[] = "usb";

/// Stack of the USB task, in bytes (the task seam of ESP-IDF takes
/// bytes): the install of esp_tinyusb and its log, and the quiet of the
/// download, run on it. Checked by K5 (tools/stack_budget).
constexpr std::uint32_t kUsbTaskStackBytes = 6144;

/// Priority of the USB task, below the Wi-Fi and confirm tasks: nothing
/// in it is urgent.
constexpr std::uint32_t kUsbTaskPriority = 4;

/// Wait between two rounds of the USB task: a download asked starts at
/// most this late, a cable change is seen within one power round more.
constexpr core::Delay<core::ms> kUsbRoundPeriod{250};

/// Stack of the TinyUSB task that esp_tinyusb starts, in bytes: its
/// default, as in the image that enumerated at 480 Mbit/s on board 2.
/// Our serial callbacks run on it. Checked by K5.
constexpr std::size_t kTinyUsbTaskStackBytes = 4096;

/// Priority of the TinyUSB task: the default of esp_tinyusb.
constexpr std::uint8_t kTinyUsbTaskPriority = 5;

/// Core of the TinyUSB task: the default of esp_tinyusb on two cores.
constexpr int kTinyUsbTaskCore = 1;

/// No GPIO watches VBUS: the charger tells the cable (VBUS_GD).
constexpr int kNoVbusMonitorPin = -1;

/// Bytes the receive callback reads at a time from the FIFO of the port.
constexpr std::size_t kSerialReadChunkBytes = 64;

/// What ends an answer line on the serial port.
constexpr char kAnswerEnd = '\n';

}  // namespace usb_shell
