// uses-cert: stamp-file GOLD D604-30E2-7030-6F3E
/// @file
/// The name of a sleep of the Wi-Fi station on the health card.
#pragma once

#include <string_view>

#include "boot/roam_types.hpp"

namespace boot {

/// The name the health card gives to the sleep of the station. Pure.
[[nodiscard]] std::string_view powerSaveName(StationPowerSave mode) noexcept;

}  // namespace boot
