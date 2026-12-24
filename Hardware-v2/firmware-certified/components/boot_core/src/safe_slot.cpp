// uses-cert: stamp-file GOLD F3C9-9482-8D36-D6AF
/// @file
/// Search for a bootable safe image and the boot into a chosen slot.

#include "boot/safe_slot.hpp"

#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"

namespace boot {

namespace {

/// True for the safe image when it is not the one running now: booting the
/// running image again would restart it into itself.
// uses-cert: stamp GOLD 3052-E40D-B148-0F42
bool isRestorableSafe(const SlotInfo& slot) noexcept
{
    return slot.content() == SlotContent::Safe && !slot.isRunning();
}

}  // namespace

// uses-cert: stamp GOLD C9DF-DE8E-2B63-BB4D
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

// uses-cert: stamp GOLD AC61-B0CF-8863-D416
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
