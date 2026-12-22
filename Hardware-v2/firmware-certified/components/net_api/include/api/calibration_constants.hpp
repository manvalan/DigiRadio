// uses-cert: stamp-file GOLD 7377-DCD7-EFB0-3918
/// @file
/// Ranges of the crystal settings as the HTTP layer takes them (AN649).
#pragma once

#include <cstdint>

namespace api {

/// Largest IBIAS.
constexpr std::uint8_t kCrystalBiasSettingMax = 127;

/// Largest CTUN.
constexpr std::uint8_t kCrystalTrimSettingMax = 63;

}  // namespace api
