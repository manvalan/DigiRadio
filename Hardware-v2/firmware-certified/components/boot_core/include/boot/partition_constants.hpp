// uses-cert: stamp-file GOLD D24F-12A3-13C2-248F
/// @file
/// Names of the OTA slots and of the safe Wi-Fi credentials in NVS.
#pragma once

#include <cstdint>

namespace boot {

/// Number of OTA application slots on the flash.
constexpr std::uint8_t kOtaSlotCount = 2;

/// NVS namespace that stores the home Wi-Fi taken from the safe image.
constexpr char kSafeWifiNamespace[] = "safe_wifi";

/// NVS key of the safe Wi-Fi network name.
constexpr char kSafeWifiSsidKey[] = "ssid";

/// NVS key of the safe Wi-Fi passphrase.
constexpr char kSafeWifiPassKey[] = "pass";

}  // namespace boot
