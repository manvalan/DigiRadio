// uses-cert: stamp-file GOLD 81A7-2E44-3F8B-0B1F
/// @file
/// Rules that pick the OTA slot to write.

#include "boot/ota_target_selector.hpp"

#include "boot/slot_info.hpp"

namespace boot {

namespace {

/// True when the two descriptions are different slots, exactly one of
/// which is running.
// uses-cert: stamp GOLD D6A5-0722-2750-0B06
bool describesDistinctSlots(const SlotInfo& first,
                            const SlotInfo& second) noexcept
{
    return first.index() != second.index() &&
           first.isRunning() != second.isRunning();
}

/// The slot that the running firmware was started from.
// uses-cert: stamp GOLD ACCB-7B7E-0B99-35B4
const SlotInfo& runningOf(const SlotInfo& first,
                          const SlotInfo& second) noexcept
{
    return first.isRunning() ? first : second;
}

/// The slot that is not running.
// uses-cert: stamp GOLD 1F48-A21E-A9F1-7B08
const SlotInfo& otherOf(const SlotInfo& first, const SlotInfo& second) noexcept
{
    return first.isRunning() ? second : first;
}

/// Target for a table that is consistent: the running slot decides.
// uses-cert: stamp GOLD 743D-FDDD-C949-F9F2
std::expected<core::SlotIndex, RefusalReason> targetAgainst(
    const SlotInfo& running, const SlotInfo& other) noexcept
{
    if (running.content() == SlotContent::Empty) {
        return std::unexpected(RefusalReason::InvalidTable);
    }
    if (other.content() == SlotContent::Safe) {
        return std::unexpected(RefusalReason::NoWritableSlot);
    }
    if (running.content() == SlotContent::Production) {
        return std::unexpected(RefusalReason::NoSafeSlotReachable);
    }
    return other.index();
}

}  // namespace

// uses-cert: stamp GOLD AF74-E8AA-8DEE-7056
std::expected<core::SlotIndex, RefusalReason> OtaTargetSelector::select(
    const SlotInfo& slot0, const SlotInfo& slot1) noexcept
{
    if (!describesDistinctSlots(slot0, slot1)) {
        return std::unexpected(RefusalReason::InvalidTable);
    }
    return targetAgainst(runningOf(slot0, slot1), otherOf(slot0, slot1));
}

}  // namespace boot
