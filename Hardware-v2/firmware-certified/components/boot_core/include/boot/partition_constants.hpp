// uses-cert: stamp-file GOLD 6C3A-501F-A187-CB64
/// @file
/// Names of the OTA slots and of the safe Wi-Fi credentials in NVS.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot {

/// Number of OTA application slots on the flash.
constexpr std::uint8_t kOtaSlotCount = 2;

/// Size of one OTA application slot in bytes (partitions.csv, ota_0 and ota_1).
constexpr std::size_t kOtaSlotCapacityBytes = 0x400000;

/// NVS namespace that stores the home Wi-Fi taken from the safe image.
constexpr char kSafeWifiNamespace[] = "safe_wifi";

/// NVS key of the safe Wi-Fi network name.
constexpr char kSafeWifiSsidKey[] = "ssid";

/// NVS key of the safe Wi-Fi passphrase.
constexpr char kSafeWifiPassKey[] = "pass";

}  // namespace boot
