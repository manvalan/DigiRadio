// uses-cert: stamp-file GOLD C4BC-BD94-5367-FC22
/// @file
/// Port to what the OTA data says about the slots. Reads only.
#pragma once

#include <optional>

#include "boot/slot_state.hpp"
#include "core/id_ranges.hpp"

namespace boot {

/// The states of the slots and the slot of the next boot. A read is a few
/// bytes of the OTA data and changes nothing, so any task may make it.
// uses-cert: stamp GOLD 2D88-B2AA-9603-58AD
class ISlotStates {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISlotStates() = default;

    /// State of the slot; empty when it cannot be read or the OTA data has
    /// no record of the slot.
    [[nodiscard]] virtual std::optional<SlotState> stateOf(
        core::SlotIndex slot) const = 0;

    /// Slot of the boot partition; empty when it cannot be read.
    [[nodiscard]] virtual std::optional<core::SlotIndex> bootSlot() const = 0;
};

}  // namespace boot
