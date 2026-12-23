// uses-cert: stamp-file GOLD B4EA-6B0E-F9AF-A71C
/// @file
/// Slot states read through the seam.

#include "boot_shell/esp_slot_states.hpp"

#include "boot_shell/ota_subtypes.hpp"
#include "boot_shell/slot_state_codes.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD 8187-D2C4-E5DD-3531
std::optional<boot::SlotState> EspSlotStates::stateOf(
    core::SlotIndex slot) const
{
    const auto code = api_.slotState(subtypeOfSlot(slot.value().value()));
    if (!code) {
        return std::nullopt;
    }
    return slotStateOfCode(*code);
}

// uses-cert: stamp GOLD 16A5-2370-F472-0567
std::optional<core::SlotIndex> EspSlotStates::bootSlot() const
{
    const auto subtype = api_.bootSubtype();
    if (!subtype) {
        return std::nullopt;
    }
    const auto index = core::SlotIndex::make(
        core::Id<core::SlotTag>{slotOfSubtype(*subtype)});
    if (!index) {
        return std::nullopt;
    }
    return *index;
}

}  // namespace boot_shell
