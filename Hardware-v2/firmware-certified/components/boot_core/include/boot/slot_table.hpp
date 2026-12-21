// uses-cert: stamp-file GOLD E597-29B7-DE33-BC80
/// @file
/// Interface that describes the OTA slots of the flash.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/slot_info.hpp"

namespace boot {

/// Access to the description of the OTA slots. describe() reads the flash
/// and fills the working storage of the concrete table; it changes no slot.
// uses-cert: stamp GOLD E7C9-6758-334A-B2F6
class ISlotTable {
public:
    /// Lets the concrete table release its resources.
    virtual ~ISlotTable() = default;

    /// Reads the slot with the given index and describes what it holds.
    [[nodiscard]] virtual std::expected<SlotInfo, SlotError> describe(
        std::uint8_t index) = 0;

    /// Index of the slot the running firmware was started from.
    [[nodiscard]] virtual std::uint8_t runningIndex() const = 0;
};

}  // namespace boot
