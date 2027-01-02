// uses-cert: stamp-file GOLD B4B7-0EC7-66B3-1EFF
/// @file
/// Limits of the sleep the Wi-Fi station is asked (§15 in
/// elementi/rete-lenta-scheda1.md).
#pragma once

#include <cstdint>

namespace boot {

/// Most times the start of the station gives the driver the sleep kept,
/// when the sleep kept changes while it is given. Three are enough: each
/// change needs a new reading of VBUS, and those come seconds apart.
constexpr std::uint32_t kPowerSaveReapplyLimit = 3;

}  // namespace boot
