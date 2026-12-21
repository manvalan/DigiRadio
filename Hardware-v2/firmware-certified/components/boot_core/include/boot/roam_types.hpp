// uses-cert: stamp-file GOLD B3F9-59FA-3759-FF21
/// @file
/// What the station knows about the nodes of its network.
#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "boot/boot_error.hpp"

namespace boot {

/// Hardware address of a Wi-Fi node.
using Bssid = std::array<std::uint8_t, 6>;

/// A node of the same network seen by a scan.
// uses-cert: stamp GOLD 3C8E-4F81-7DE7-8977
struct ApCandidate {
    /// Address of the node.
    Bssid bssid;
    /// Signal of the node, in dBm.
    std::int8_t rssi;
    /// Radio channel of the node.
    std::uint8_t channel;
};

/// How the station looks for the node to join in a mesh network.
// uses-cert: stamp GOLD 96D4-8DDB-92AB-F3FC
struct StaJoinSettings {
    /// Scan every channel before joining, not only until the first match.
    bool scanAllChannels;
    /// Take the strongest of the matching nodes.
    bool sortBySignal;
    /// Weakest signal accepted for a join, in dBm.
    std::int8_t minRssiDbm;
    /// 802.11k radio measurements: the node can suggest neighbours.
    bool radioMeasurements;
    /// 802.11v transition management: the node can ask to move.
    bool transitionManagement;
    /// MBO: the station tells the node what it prefers.
    bool multiBandOperation;
};

/// The node the station is joined to.
// uses-cert: stamp GOLD CD53-51AB-FE15-1E9F
struct LinkInfo {
    /// Signal of the node, in dBm.
    std::int8_t rssi;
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
