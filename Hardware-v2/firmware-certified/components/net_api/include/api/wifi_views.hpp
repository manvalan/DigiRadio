// uses-cert: stamp-file GOLD 5414-C8C5-DD02-B715
/// @file
/// The networks a scan reports.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "api/wifi_constants.hpp"
#include "core/bounded.hpp"
#include "core/quantity.hpp"

namespace api {

/// How a network is protected.
enum class WifiSecurity : std::uint8_t {
    Open,
    Wep,
    Wpa,
    Wpa2,
    WpaWpa2,
    Wpa2Enterprise,
    Wpa3,
    Wpa2Wpa3,
    Wapi,
    Unknown,
};

/// Channels a network can be seen on.
// uses-cert: stamp GOLD BA29-D3D5-ECC2-FA43
struct WifiChannelRange {
    /// The first channel.
    static constexpr std::uint8_t kMin = 1;
    /// The last channel.
    static constexpr std::uint8_t kMax = kMaxWifiChannel;
};

/// Channel of a network.
using WifiChannel = core::Bounded<std::uint8_t, WifiChannelRange>;

/// One network seen.
// uses-cert: stamp GOLD 2C49-E288-B141-467B
struct WifiNetworkView {
    /// Name of the network.
    std::string ssid;
    /// Signal received.
    core::Level<core::dBm> rssi;
    /// Protection of the network.
    WifiSecurity security;
    /// Channel it was seen on.
    WifiChannel channel;
};

/// What a scan found.
// uses-cert: stamp GOLD 4B6B-15DF-8B69-633F
struct WifiScanReport {
    /// The networks, one per name, strongest first, hidden ones left out.
    std::vector<WifiNetworkView> networks;
};

}  // namespace api
