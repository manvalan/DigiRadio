// uses-cert: stamp-file GOLD 758D-A827-6B67-FC91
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

/// Longest time a Wi-Fi scan takes, in milliseconds, as seen in the emulator
/// (about 2.4 s); to be confirmed on the board.
constexpr std::uint32_t kWifiScanDurationMs = 2500;

/// First wait before a reconnection attempt, in milliseconds. Longer than a
/// scan, so that a retry never restarts a scan that is still running.
constexpr std::uint32_t kReconnectBaseDelayMs = 5000;

/// Longest wait between two reconnection attempts, in milliseconds.
constexpr std::uint32_t kReconnectMaxDelayMs = 60000;

/// Factor by which each failed attempt lengthens the next wait.
constexpr std::uint32_t kReconnectGrowthFactor = 2;

/// Grace after the first join, in milliseconds: the first sample that finds
/// no address does not count as a failed attempt before it ends, because
/// the association and the DHCP lease of a first join take a few seconds.
constexpr std::uint32_t kWifiFirstJoinGraceMs = 15000;

/// Transmit power of the station, in quarter dBm units: 68 is 17 dBm.
constexpr std::int8_t kWifiTxPowerQuarterDbm = 68;

static_assert(kReconnectBaseDelayMs <= kReconnectMaxDelayMs,
              "the first reconnection wait must not exceed the cap");

}  // namespace boot
