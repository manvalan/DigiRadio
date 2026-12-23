// uses-cert: stamp-file GOLD 87AF-FB76-E7AB-285E
/// @file
/// The slot states port over the read-only seam.
#pragma once

#include "boot/slot_states.hpp"
#include "boot_shell/esp_ota_state_api.hpp"

namespace boot_shell {

/// Reads the OTA data at each call and keeps nothing.
// uses-cert: stamp GOLD 6718-3BF5-91E0-9A64
class EspSlotStates final : public boot::ISlotStates {
public:
    /// Reads through the seam, which must outlive the adapter.
    // uses-cert: stamp GOLD 889E-ECE2-7555-D780
    explicit EspSlotStates(const IEspOtaStateApi& api) noexcept : api_(api) {}

    /// State of the slot.
    [[nodiscard]] std::optional<boot::SlotState> stateOf(
        core::SlotIndex slot) const override;

    /// Slot of the boot partition.
    [[nodiscard]] std::optional<core::SlotIndex> bootSlot() const override;

private:
    const IEspOtaStateApi& api_;
};

}  // namespace boot_shell
