// uses-cert: stamp-file GOLD 16B8-82D7-CF2B-614A
/// @file
/// Rules that pick the OTA slot to write.

#include "boot/ota_target_selector.hpp"

#include "boot/slot_info.hpp"

namespace boot {

namespace {

/// True when the two descriptions are different slots, exactly one of
/// which is running.
// uses-cert: stamp GOLD B9FC-761D-7194-AACB
bool describesDistinctSlots(const SlotInfo& first,
                            const SlotInfo& second) noexcept
{
    return first.index() != second.index() &&
           first.isRunning() != second.isRunning();
}

/// The slot that the running firmware was started from.
// uses-cert: stamp GOLD 9BA6-C9FC-1810-E862
const SlotInfo& runningOf(const SlotInfo& first,
                          const SlotInfo& second) noexcept
{
    return first.isRunning() ? first : second;
}

/// The slot that is not running.
// uses-cert: stamp GOLD C406-9E17-1B67-4945
const SlotInfo& otherOf(const SlotInfo& first, const SlotInfo& second) noexcept
{
    return first.isRunning() ? second : first;
}

/// Target for a table that is consistent: the running slot decides.
// uses-cert: stamp GOLD E97B-16B2-7D5A-9340
std::expected<std::uint8_t, RefusalReason> targetAgainst(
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

// uses-cert: stamp GOLD 4B0F-1DE6-F51E-0559
std::expected<std::uint8_t, RefusalReason> OtaTargetSelector::select(
    const SlotInfo& slot0, const SlotInfo& slot1) noexcept
{
    if (!describesDistinctSlots(slot0, slot1)) {
        return std::unexpected(RefusalReason::InvalidTable);
    }
    return targetAgainst(runningOf(slot0, slot1), otherOf(slot0, slot1));
}

}  // namespace boot
