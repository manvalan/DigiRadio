// uses-cert: stamp-file GOLD 3865-4682-C62C-F3AF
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
// uses-cert: stamp GOLD A657-B2DE-7CAE-C0A5
struct ApCandidate {
    /// Address of the node.
    Bssid bssid;
    /// Signal of the node.
    core::Level<core::dBm> rssi{0};
    /// Radio channel of the node.
    std::uint8_t channel;
};

/// How the station looks for the node to join in a mesh network.
// uses-cert: stamp GOLD 5E61-77E4-BB95-AED3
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
// uses-cert: stamp GOLD C33E-4A72-725C-D954
struct LinkInfo {
    /// Signal of the node.
    core::Level<core::dBm> rssi{0};
    /// Address of the node.
    Bssid bssid;
    /// Radio channel of the node.
    std::uint8_t channel;
};

/// What the roaming did so far, for the health card.
// uses-cert: stamp GOLD 1DB2-EABA-5C8F-43BD
struct RoamStats {
    /// Moves to another node that were requested.
    std::uint32_t moves;
    /// Last failure of a scan or of a move, empty when none failed.
    std::optional<BootError> lastError;
};

}  // namespace boot
