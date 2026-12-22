// uses-cert: stamp-file GOLD B23D-7D1D-C500-0459
/// @file
/// Length limits of Wi-Fi credentials, from the IEEE 802.11 and WPA2 rules.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace boot {

/// Longest network name (SSID) in bytes.
constexpr std::size_t kWifiSsidMaxBytes = 32;

/// Shortest WPA2 passphrase in bytes.
constexpr std::size_t kWifiPassphraseMinBytes = 8;

/// Longest WPA2 passphrase in bytes.
constexpr std::size_t kWifiPassphraseMaxBytes = 63;

/// Hexadecimal digits of a pre-shared key given in place of a passphrase
/// (IEEE 802.11i). It is also the size of the driver's password field, which
/// such a key fills with no terminator.
constexpr std::size_t kWifiPskHexDigits = 64;

/// Longest time a Wi-Fi scan takes, as seen in the emulator (about 2.4 s); to
/// be confirmed on the board.
constexpr core::Delay<core::ms> kWifiScanDuration{2500};

/// First wait before a reconnection attempt. Longer than a
/// scan, so that a retry never restarts a scan that is still running.
constexpr core::Delay<core::ms> kReconnectBaseDelay{5000};

/// Longest wait between two reconnection attempts.
constexpr core::Delay<core::ms> kReconnectMaxDelay{60000};

/// Factor by which each failed attempt lengthens the next wait.
constexpr std::uint32_t kReconnectGrowthFactor = 2;

/// Grace after the first join: the first sample that finds
/// no address does not count as a failed attempt before it ends, because
/// the association and the DHCP lease of a first join take a few seconds.
constexpr core::Delay<core::ms> kWifiFirstJoinGrace{15000};

/// Transmit power of the station, in quarter dBm units: 68 is 17 dBm.
constexpr std::int8_t kWifiTxPowerQuarterDbm = 68;

/// Failed attempts in a row with one store of credentials after which the
/// station tries the other one (K9).
constexpr std::uint32_t kCredentialSwitchAfterFailures = 5;

static_assert(kReconnectBaseDelay <= kReconnectMaxDelay,
              "the first reconnection wait must not exceed the cap");

}  // namespace boot
