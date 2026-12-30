// uses-cert: stamp-file GOLD 2037-E03D-AC97-C85A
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

/// How much the station lets its radio sleep between two beacons, in the
/// order of the ESP-IDF power save types.
enum class StationPowerSave : std::uint8_t {
    /// Always awake: a packet is received as soon as it arrives.
    None,
    /// Modem sleep woken at every DTIM: the default of the driver.
    MinModem,
    /// Modem sleep woken at the listen interval.
    MaxModem,
};

/// How the station looks for the node to join in a mesh network.
// uses-cert: stamp GOLD 1250-B87B-A33B-EA44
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
    /// Sleep asked of the radio once the driver has started.
    StationPowerSave powerSave;
};

/// The node the station is joined to.
// uses-cert: stamp GOLD E783-76B7-6913-111B
struct LinkInfo {
    /// Signal of the node.
    core::Level<core::dBm> rssi{0};
    /// Address of the node.
    Bssid bssid;
    /// Radio channel of the node.
    std::uint8_t channel;
    /// Sleep the driver holds, as read from it.
    StationPowerSave powerSave;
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
