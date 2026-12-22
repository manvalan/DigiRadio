// uses-cert: stamp-file GOLD 517A-2C7F-0C38-24E2
/// @file
/// Search for a bootable safe image and the boot into a chosen slot.

#include "boot/safe_slot.hpp"

#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"

namespace boot {

namespace {

/// True for the safe image when it is not the one running now: booting the
/// running image again would restart it into itself.
// uses-cert: stamp GOLD EF73-A5C7-4E59-2E5F
bool isRestorableSafe(const SlotInfo& slot) noexcept
{
    return slot.content() == SlotContent::Safe && !slot.isRunning();
}

}  // namespace

// uses-cert: stamp GOLD BF2C-DAA4-A000-C170
std::expected<std::optional<core::SlotIndex>, BootError> findRestorableSafeSlot(
    ISlotTable& slots)
{
    for (std::uint8_t index = 0; index < kOtaSlotCount; ++index) {
        const auto described = slots.describe(SlotNumber{index});
        if (!described) {
            return std::unexpected(BootError::SlotReadFailed);
        }
        if (isRestorableSafe(*described)) {
            return std::optional<core::SlotIndex>(described->index());
        }
    }
    return std::optional<core::SlotIndex>{};
}

// uses-cert: stamp GOLD 67EE-ED50-FC80-4290
std::expected<void, BootError> bootIntoSlot(IBootControl& control,
                                            core::SlotIndex index)
{
    const auto selected = control.selectSlot(index.value());
    if (!selected) {
        return std::unexpected(selected.error());
    }
    control.restart();
    return {};
}

}  // namespace boot
