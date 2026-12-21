// uses-cert: stamp-file GOLD 1FA6-BD67-59E8-3B38
/// @file
/// Length limits of Wi-Fi credentials, from the IEEE 802.11 and WPA2 rules.
#pragma once

#include <cstddef>
#include <cstdint>

namespace boot {

/// Longest network name (SSID) in bytes.
constexpr std::size_t kWifiSsidMaxBytes = 32;

/// Shortest WPA2 passphrase in bytes.
constexpr std::size_t kWifiPassphraseMinBytes = 8;

/// Longest WPA2 passphrase in bytes.
constexpr std::size_t kWifiPassphraseMaxBytes = 63;

/// First wait before a reconnection attempt, in milliseconds.
constexpr std::uint32_t kReconnectBaseDelayMs = 1000;

/// Longest wait between two reconnection attempts, in milliseconds.
constexpr std::uint32_t kReconnectMaxDelayMs = 60000;

/// Factor by which each failed attempt lengthens the next wait.
constexpr std::uint32_t kReconnectGrowthFactor = 2;

/// Transmit power of the station, in quarter dBm units: 68 is 17 dBm.
constexpr std::int8_t kWifiTxPowerQuarterDbm = 68;

static_assert(kReconnectBaseDelayMs <= kReconnectMaxDelayMs,
              "the first reconnection wait must not exceed the cap");

}  // namespace boot
