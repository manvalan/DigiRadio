// uses-cert: stamp-file GOLD 2D9E-7B58-DCB7-BCF1
/// @file
/// What the station knows about the nodes of its network.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "boot/boot_error.hpp"
#include "core/quantity.hpp"

namespace boot {

/// Hardware address of a Wi-Fi node.
using Bssid = std::array<std::uint8_t, 6>;

/// A node of the same network seen by a scan.
// uses-cert: stamp GOLD CA51-A6E6-75D9-2AD4
struct ApCandidate {
    /// Address of the node.
    Bssid bssid;
    /// Signal of the node.
    core::Level<core::dBm> rssi{0};
    /// Radio channel of the node.
    std::uint8_t channel;
};

/// How the station looks for the node to join in a mesh network.
// uses-cert: stamp GOLD 43E1-3E3F-0485-7FA2
struct StaJoinSettings {
    /// Scan every channel before joining, not only until the first match.
    bool scanAllChannels;
    /// Take the strongest of the matching nodes.
    bool sortBySignal;
    /// Weakest signal accepted for a join.
    core::Level<core::dBm> minRssiDbm{0};
    /// 802.11k radio measurements: the node can suggest neighbours.
    bool radioMeasurements;
    /// 802.11v transition management: the node can ask to move.
    bool transitionManagement;
    /// MBO: the station tells the node what it prefers.
    bool multiBandOperation;
};

/// The node the station is joined to.
// uses-cert: stamp GOLD D552-5033-30AD-263B
struct LinkInfo {
    /// Signal of the node.
    core::Level<core::dBm> rssi{0};
    /// Address of the node.
    Bssid bssid;
    /// Radio channel of the node.
    std::uint8_t channel;
};

/// What the roaming did so far, for the health card.
// uses-cert: stamp GOLD 8563-F868-7C25-D67A
struct RoamStats {
    /// Moves to another node that were requested.
    std::uint32_t moves;
    /// Last failure of a scan or of a move, empty when none failed.
    std::optional<BootError> lastError;
};

}  // namespace boot
