// uses-cert: stamp-file GOLD CBE2-72F7-DAA0-55E7
/// @file
/// Limits of the roaming between the nodes of a mesh with one network name.
#pragma once

#include <cstdint>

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

/// Time between two looks at the signal, in milliseconds.
constexpr std::uint32_t kRoamPollMs = 5000;

static_assert(kRoamHysteresisDb > 0, "the hysteresis must be positive");
static_assert(kWifiMinJoinRssiDbm < kRoamThresholdDbm,
              "a node may be joined below the threshold that triggers a move");

}  // namespace boot
