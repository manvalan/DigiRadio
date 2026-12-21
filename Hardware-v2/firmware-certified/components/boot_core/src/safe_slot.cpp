// uses-cert: stamp-file GOLD 56BF-ECFF-5334-AEE1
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

// uses-cert: stamp GOLD EF0F-CA98-0F5C-0A65
std::expected<std::optional<std::uint8_t>, BootError> findRestorableSafeSlot(
    ISlotTable& slots)
{
    for (std::uint8_t index = 0; index < kOtaSlotCount; ++index) {
        const auto described = slots.describe(index);
        if (!described) {
            return std::unexpected(BootError::SlotReadFailed);
        }
        if (isRestorableSafe(*described)) {
            return std::optional<std::uint8_t>(index);
        }
    }
    return std::optional<std::uint8_t>{};
}

// uses-cert: stamp GOLD 4150-6DD1-7C3B-19D5
std::expected<void, BootError> bootIntoSlot(IBootControl& control,
                                            std::uint8_t index)
{
    const auto selected = control.selectSlot(index);
    if (!selected) {
        return std::unexpected(selected.error());
    }
    control.restart();
    return {};
}

}  // namespace boot
