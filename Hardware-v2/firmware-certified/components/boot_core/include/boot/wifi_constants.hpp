// uses-cert: stamp-file GOLD 3C0D-42B8-1285-BCCF
/// @file
/// Length limits of Wi-Fi credentials, from the IEEE 802.11 and WPA2 rules.
#pragma once

#include <cstddef>

namespace boot {

/// Longest network name (SSID) in bytes.
constexpr std::size_t kWifiSsidMaxBytes = 32;

/// Shortest WPA2 passphrase in bytes.
constexpr std::size_t kWifiPassphraseMinBytes = 8;

/// Longest WPA2 passphrase in bytes.
constexpr std::size_t kWifiPassphraseMaxBytes = 63;

}  // namespace boot
