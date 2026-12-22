// uses-cert: stamp-file GOLD 25E6-F415-CE6D-EB97
/// @file
/// Interface that describes the OTA slots of the flash.
#pragma once

#include <cstdint>
#include <expected>

#include "boot/slot_info.hpp"

namespace boot {

/// Access to the description of the OTA slots. describe() reads the flash
/// and fills the working storage of the concrete table; it changes no slot.
// uses-cert: stamp GOLD 5B48-0C7D-C042-4C70
class ISlotTable {
public:
    /// Lets the concrete table release its resources.
    virtual ~ISlotTable() = default;

    /// Reads the slot with the given number and describes what it holds.
    [[nodiscard]] virtual std::expected<SlotInfo, SlotError> describe(
        SlotNumber number) = 0;

    /// Index of the slot the running firmware was started from.
    [[nodiscard]] virtual SlotNumber runningIndex() const = 0;
};

}  // namespace boot
