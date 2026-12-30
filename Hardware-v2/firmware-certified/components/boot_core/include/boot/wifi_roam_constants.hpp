// uses-cert: stamp-file GOLD AB9F-8E22-CE48-C862
/// @file
/// Limits of the roaming between the nodes of a mesh with one network name.
#pragma once

#include <cstdint>

#include "boot/roam_types.hpp"
#include "core/quantity.hpp"

namespace boot {

/// Signal below which the station looks for a better node.
constexpr core::Level<core::dBm> kRoamThresholdDbm{-70};

/// How much stronger another node must be to be worth the move.
constexpr core::Level<core::dB> kRoamHysteresisDb{8};

/// Weakest signal at which the station accepts to join a node.
constexpr core::Level<core::dBm> kWifiMinJoinRssiDbm{-85};

/// Shortest time between two roamings.
constexpr core::Delay<core::ms> kRoamMinInterval{60000};

/// Weak readings in a row needed before a roaming is considered.
constexpr std::uint32_t kRoamWeakReadingsRequired = 3;

/// Most nodes of the network kept from one scan.
constexpr std::uint8_t kRoamMaxScanNodes = 10;

/// Time between two looks at the signal.
constexpr core::Delay<core::ms> kRoamPoll{5000};

/// Shortest time between two scans. A scan takes the radio
/// off the channel for about two seconds, so it is not repeated at every look.
constexpr core::Delay<core::ms> kRoamScanInterval{30000};

/// Longest a scan of the roaming may take before it is given up. A scan of
/// every channel takes about three seconds.
constexpr core::Delay<core::ms> kRoamScanTimeLimit{6000};

/// How the station joins: every channel, strongest node, 802.11k/v and MBO.
/// The sleep of its radio follows the supply (wantedPowerSave).
constexpr StaJoinSettings kStaJoinSettings{true, true, kWifiMinJoinRssiDbm,
                                           true, true, true};

static_assert(kRoamHysteresisDb > core::Level<core::dB>{0},
              "the hysteresis must be positive");
static_assert(kWifiMinJoinRssiDbm < kRoamThresholdDbm,
              "a node may be joined below the threshold that triggers a move");

}  // namespace boot
