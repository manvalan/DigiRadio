// uses-cert: stamp-file GOLD 27E3-FEB1-15F3-381C
/// @file
/// Limits of the copy of the proven home network into the safe Wi-Fi
/// namespace, and how long a link must hold before it is proven.
#pragma once

#include <cstddef>

#include "boot/wifi_constants.hpp"

namespace boot {

/// How long the station must stay connected with the same credentials
/// before they are copied.
constexpr core::Delay<core::ms> kMirrorSettle{30000};

/// Longest network name the safe image reads whole: it keeps the last byte
/// of its field for the terminator.
constexpr std::size_t kSafeImageSsidMaxBytes = kWifiSsidMaxBytes - 1;

/// Longest password the safe image reads whole, for the same reason.
constexpr std::size_t kSafeImagePassMaxBytes = kWifiPskHexDigits - 1;

}  // namespace boot
