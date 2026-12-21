// uses-cert: stamp-file GOLD 6006-CAF7-E901-CE4C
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
