// uses-cert: stamp-file GOLD 2E1E-256A-EF0A-2DC6
/// @file
/// The image state codes of ESP-IDF as slot states.
#pragma once

#include <optional>

#include "boot/slot_state.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// The state of an esp_ota_img_states_t code; empty for a code ESP-IDF does
/// not define.
[[nodiscard]] std::optional<boot::SlotState> slotStateOfCode(
    EspCode code) noexcept;

}  // namespace boot_shell
