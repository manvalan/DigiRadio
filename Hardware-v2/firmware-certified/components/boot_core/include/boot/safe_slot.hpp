// uses-cert: stamp-file GOLD 3FBD-AF71-1F0C-18C6
/// @file
/// Helpers that find the safe image on the flash and boot into a slot.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "boot/boot_control.hpp"
#include "boot/boot_error.hpp"
#include "boot/slot_table.hpp"

namespace boot {

/// Index of the slot that holds the safe image and is not running, or no
/// value when there is none. A slot that cannot be read is an error, never
/// taken for an empty flash.
[[nodiscard]] std::expected<std::optional<std::uint8_t>, BootError>
findRestorableSafeSlot(ISlotTable& slots);

/// Selects the slot for the next boot and restarts the board. The restart is
/// asked only once the selection has succeeded.
[[nodiscard]] std::expected<void, BootError> bootIntoSlot(IBootControl& control,
                                                          std::uint8_t index);

}  // namespace boot
