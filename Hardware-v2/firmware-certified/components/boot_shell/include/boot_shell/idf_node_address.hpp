// uses-cert: stamp-file GOLD FF13-A466-74DF-5E4B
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
// uses-cert: stamp GOLD BF65-B671-CDD7-D4B5
[[nodiscard]] inline boot::Bssid addressOf(
    const std::uint8_t (&raw)[kIdfBssidBytes])
{
    boot::Bssid bssid{};
    std::copy(std::begin(raw), std::end(raw), bssid.begin());
    return bssid;
}

}  // namespace boot_shell
