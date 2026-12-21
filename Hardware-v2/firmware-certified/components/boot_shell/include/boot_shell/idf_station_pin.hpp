// uses-cert: stamp-file GOLD 236A-4C1E-21A0-B821
/// @file
/// Release of the node a station was pinned to, through ESP-IDF.
#pragma once

#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Clears the pinned address of the station settings, so that the next join
/// may pick any node of the network. The station keeps its other settings.
[[nodiscard]] EspResult<void> clearPinnedNode();

}  // namespace boot_shell
