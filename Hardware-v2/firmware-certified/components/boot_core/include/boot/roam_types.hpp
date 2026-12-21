// uses-cert: stamp-file GOLD 5C06-5911-DC50-5587
/// @file
/// What the station knows about the nodes of its network.
#pragma once

#include <array>
#include <cstdint>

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

}  // namespace boot
