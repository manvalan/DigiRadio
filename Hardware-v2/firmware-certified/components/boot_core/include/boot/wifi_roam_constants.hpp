// uses-cert: stamp-file GOLD 7896-C27A-EFFC-6718
/// @file
/// Limits of the roaming between the nodes of a mesh with one network name.
#pragma once

#include <cstdint>

#include "boot/roam_types.hpp"

namespace boot {

/// Signal below which the station looks for a better node, in dBm.
constexpr std::int8_t kRoamThresholdDbm = -70;

/// How much stronger, in dB, another node must be to be worth the move.
constexpr std::int8_t kRoamHysteresisDb = 8;

/// Weakest signal at which the station accepts to join a node, in dBm.
constexpr std::int8_t kWifiMinJoinRssiDbm = -85;

/// Shortest time between two roamings, in milliseconds.
constexpr std::uint32_t kRoamMinIntervalMs = 60000;

/// Weak readings in a row needed before a roaming is considered.
constexpr std::uint32_t kRoamWeakReadingsRequired = 3;

/// Most nodes of the network kept from one scan.
constexpr std::uint8_t kRoamMaxScanNodes = 10;

/// Time between two looks at the signal, in milliseconds.
constexpr std::uint32_t kRoamPollMs = 5000;

/// Shortest time between two scans, in milliseconds. A scan takes the radio
/// off the channel for about two seconds, so it is not repeated at every look.
constexpr std::uint32_t kRoamScanIntervalMs = 30000;

/// How the station joins: every channel, strongest node, 802.11k/v and MBO.
constexpr StaJoinSettings kStaJoinSettings{true, true, kWifiMinJoinRssiDbm,
                                           true, true, true};

static_assert(kRoamHysteresisDb > 0, "the hysteresis must be positive");
static_assert(kWifiMinJoinRssiDbm < kRoamThresholdDbm,
              "a node may be joined below the threshold that triggers a move");

}  // namespace boot
