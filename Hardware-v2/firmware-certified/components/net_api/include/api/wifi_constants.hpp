// uses-cert: stamp-file GOLD 9856-9380-79DF-DA1D
/// @file
/// Values of the Wi-Fi routes.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"

namespace api {

/// reboot_in_sec of a Wi-Fi change: zero, as the radio does not restart. The
/// app still reads the member.
constexpr core::Delay<core::s> kNoRestart{0};

/// Highest channel a network can be seen on.
constexpr std::uint8_t kMaxWifiChannel = 177;

/// Words of api::WifiSecurity, indexed by its value, as the legacy firmware.
constexpr auto kWifiSecurityWords = std::to_array<std::string_view>(
    {"open", "wep", "wpa", "wpa2", "wpa_wpa2", "wpa2_enterprise", "wpa3",
     "wpa2_wpa3", "wapi", "unknown"});

}  // namespace api
