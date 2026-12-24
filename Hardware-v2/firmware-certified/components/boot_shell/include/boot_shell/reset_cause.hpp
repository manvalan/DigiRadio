// uses-cert: stamp-file GOLD D09A-7BEC-70BB-1B16
/// @file
/// Translation of the chip's raw reset code into the boot core's cause.
#pragma once

#include "boot/reset_reason.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

/// Raw cause of the given chip reset code. A code outside the table, or a
/// negative one, is Unknown.
[[nodiscard]] boot::RawResetReason rawResetFromChip(EspCode code) noexcept;

}  // namespace boot_shell
