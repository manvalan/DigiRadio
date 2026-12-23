// uses-cert: stamp-file GOLD EEBE-F3B8-C444-804D
/// @file
/// Decision of the boot loop guard on each boot and clearing on stability.

#include "boot/boot_loop_guard.hpp"

namespace boot {

namespace {

/// Power-on, software, RESET-button and deep-sleep resets are normal. A
/// brownout is a power event, not a fault of the image, and is normal too.
/// Any other cause, including one the history does not name, is treated as a
/// fault, so that a boot loop caused by it still reaches the safe image.
// uses-cert: stamp GOLD 0F7B-AFC3-5B5D-6D95
bool isAbnormal(ResetKind kind) noexcept
{
    return kind != ResetKind::PowerOn && kind != ResetKind::Software &&
           kind != ResetKind::External && kind != ResetKind::DeepSleep &&
           kind != ResetKind::Brownout;
}

}  // namespace

// uses-cert: stamp GOLD 1FA9-0255-0FCC-7CFA
BootLoopGuard::BootLoopGuard(IResetHistory& history,
                             std::uint8_t maxAbnormal) noexcept
    : history_(history), maxAbnormal_(maxAbnormal)
{
}

/// Every boot stores the counter, even unchanged, so that a stored write is
/// the proof of this boot. A counter that cannot be read leaves the boot at
/// the limit, with no write.
// uses-cert: stamp GOLD 061F-8A52-30ED-2395
void BootLoopGuard::recordBoot() noexcept
{
    historyError_ = {};
    action_ = GuardAction::ContinueBoot;
    recorded_ = false;
    const auto counted = history_.abnormalCount();
    if (!counted.has_value()) {
        recordFailure(counted.error());
        action_ = GuardAction::GoToSafe;
        return;
    }
    if (counted.value() >= maxAbnormal_) {
        decideHeldBoot(counted.value());
    } else if (isAbnormal(history_.lastReset())) {
        decideAbnormalBoot(counted.value());
    } else {
        storeCount(counted.value());
    }
    recorded_ = historyError_.has_value();
}

/// The count is cleared only when it holds something to clear. A failure is
/// not kept: historyError() would make it a fault that rejects the image.
// uses-cert: stamp GOLD 5B60-921E-DD9E-4D7D
std::expected<void, HistoryError> BootLoopGuard::onStable() noexcept
{
    const auto counted = history_.abnormalCount();
    if (!counted.has_value()) {
        return std::unexpected(counted.error());
    }
    if (counted.value() == 0) {
        return {};
    }
    return history_.storeAbnormalCount(0);
}

/// A history that failed in this boot is left alone.
// uses-cert: stamp GOLD 8B98-9330-46C0-007B
void BootLoopGuard::holdAtLimit() noexcept
{
    if (historyError_.has_value()) {
        storeCount(maxAbnormal_);
    }
}

/// The count never passes the limit. A boot whose history failed cannot be
/// counted, so it must not be restarted: that would have no end.
// uses-cert: stamp GOLD BFD4-0EAD-F2A2-4385
void BootLoopGuard::recordFailedBoot() noexcept
{
    const auto counted = history_.abnormalCount();
    if (!counted.has_value()) {
        recordFailure(counted.error());
        action_ = GuardAction::GoToSafe;
        return;
    }
    const bool reachesLimit = counted.value() + 1 >= maxAbnormal_;
    storeCount(reachesLimit ? maxAbnormal_
                            : static_cast<std::uint8_t>(counted.value() + 1));
    if (reachesLimit || !historyError_.has_value()) {
        action_ = GuardAction::GoToSafe;
    }
}

/// The safe image was needed and could not be had: it is asked for again,
/// whatever the reset. The count stays until a stable boot clears it, or
/// until another image runs, which the history counts from zero.
// uses-cert: stamp GOLD 3EE1-D337-01D5-BB94
void BootLoopGuard::decideHeldBoot(std::uint8_t count) noexcept
{
    action_ = GuardAction::GoToSafe;
    storeCount(count);
}

/// Whether the counter write of this boot succeeded.
// uses-cert: stamp GOLD 6859-537D-B0ED-C310
bool BootLoopGuard::bootWasRecorded() const noexcept
{
    return recorded_;
}

// uses-cert: stamp GOLD 91C3-7171-9A72-7764
GuardAction BootLoopGuard::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD 1FF2-DE75-158D-04AF
std::expected<void, HistoryError> BootLoopGuard::historyError() const noexcept
{
    return historyError_;
}

/// Reaching the limit sends the boot to the safe image and starts the count
/// over; any other abnormal boot adds one to the count.
// uses-cert: stamp GOLD F3CD-5255-9B03-33CE
void BootLoopGuard::decideAbnormalBoot(std::uint8_t count) noexcept
{
    const bool reachesLimit = count + 1 >= maxAbnormal_;
    action_ = reachesLimit ? GuardAction::GoToSafe : GuardAction::ContinueBoot;
    const std::uint8_t next = reachesLimit
                                  ? std::uint8_t{0}
                                  : static_cast<std::uint8_t>(count + 1);
    storeCount(next);
}

// uses-cert: stamp GOLD 037D-90BB-76E4-5587
void BootLoopGuard::storeCount(std::uint8_t count) noexcept
{
    const auto written = history_.storeAbnormalCount(count);
    if (!written.has_value()) {
        recordFailure(written.error());
    }
}

/// Keeps the first failure of the boot: a later success never hides it.
// uses-cert: stamp GOLD AE82-2802-DF92-24C1
void BootLoopGuard::recordFailure(HistoryError error) noexcept
{
    if (historyError_.has_value()) {
        historyError_ = std::unexpected(error);
    }
}

}  // namespace boot
