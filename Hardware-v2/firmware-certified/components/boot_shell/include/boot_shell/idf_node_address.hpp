// uses-cert: stamp-file GOLD C865-5698-C41F-09E6
/// @file
/// The address of a node as ESP-IDF holds it, in the type of the core.
#pragma once

#include <algorithm>
#include <cstdint>
#include <iterator>

#include "boot/roam_types.hpp"
#include "boot_shell/esp_constants.hpp"

namespace boot_shell {

/// Copies the address of a node into the type of the core.
// uses-cert: stamp GOLD 326F-B374-715A-C54E
[[nodiscard]] inline boot::Bssid addressOf(
    const std::uint8_t (&raw)[kIdfBssidBytes])
{
    boot::Bssid bssid{};
    std::copy(std::begin(raw), std::end(raw), bssid.begin());
    return bssid;
}

}  // namespace boot_shell
