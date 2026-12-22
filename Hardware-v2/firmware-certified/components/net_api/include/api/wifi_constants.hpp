// uses-cert: stamp-file GOLD FDC3-D16F-0BFA-8578
/// @file
/// Values of the Wi-Fi routes.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"

namespace api {

/// Time between the answer of a Wi-Fi change and the restart.
constexpr core::Delay<core::s> kRebootDelay{3};

/// Highest channel a network can be seen on.
constexpr std::uint8_t kMaxWifiChannel = 177;

/// Words of api::WifiSecurity, indexed by its value, as the legacy firmware.
constexpr auto kWifiSecurityWords = std::to_array<std::string_view>(
    {"open", "wep", "wpa", "wpa2", "wpa_wpa2", "wpa2_enterprise", "wpa3",
     "wpa2_wpa3", "wapi", "unknown"});

}  // namespace api
