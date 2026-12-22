// uses-cert: stamp-file GOLD 8294-18DF-EED5-EB3D
/// @file
/// Decision of the boot loop guard on each boot and clearing on stability.

#include "boot/boot_loop_guard.hpp"

namespace boot {

namespace {

/// Power-on, software, RESET-button and deep-sleep resets are normal. Any
/// other cause, including one the history does not name, is treated as a
/// fault, so that a boot loop caused by it still reaches the safe image.
// uses-cert: stamp GOLD E396-403F-5A68-5396
bool isAbnormal(ResetKind kind) noexcept
{
    return kind != ResetKind::PowerOn && kind != ResetKind::Software &&
           kind != ResetKind::External && kind != ResetKind::DeepSleep;
}

}  // namespace

// uses-cert: stamp GOLD 1BAE-4C9E-A92E-698B
BootLoopGuard::BootLoopGuard(IResetHistory& history,
                             std::uint8_t maxAbnormal) noexcept
    : history_(history), maxAbnormal_(maxAbnormal)
{
}

/// Every boot stores the counter, even unchanged, so that a stored write is
/// the proof of this boot. A counter that cannot be read leaves the boot at
/// the limit, with no write.
// uses-cert: stamp GOLD C987-DCA2-0121-65E1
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

/// The count is cleared only when it holds something to clear.
// uses-cert: stamp GOLD 03E4-D679-0D20-711C
void BootLoopGuard::onStable() noexcept
{
    const auto counted = history_.abnormalCount();
    if (!counted.has_value()) {
        recordFailure(counted.error());
    } else if (counted.value() != 0) {
        storeCount(0);
    }
}

/// A history that failed in this boot is left alone.
// uses-cert: stamp GOLD D6AB-4136-4815-CC0A
void BootLoopGuard::holdAtLimit() noexcept
{
    if (historyError_.has_value()) {
        storeCount(maxAbnormal_);
    }
}

/// The count never passes the limit. A boot whose history failed cannot be
/// counted, so it must not be restarted: that would have no end.
// uses-cert: stamp GOLD F3B2-D2D8-7B78-8F68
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
/// except after a restart asked by software, which is how an update or a
/// command gets its trial. The count stays until a stable boot clears it.
// uses-cert: stamp GOLD A3BF-2478-D7D5-13AB
void BootLoopGuard::decideHeldBoot(std::uint8_t count) noexcept
{
    if (history_.lastReset() != ResetKind::Software) {
        action_ = GuardAction::GoToSafe;
    }
    storeCount(count);
}

/// Whether the counter write of this boot succeeded.
// uses-cert: stamp GOLD B1AA-B6E0-F8B8-C0EA
bool BootLoopGuard::bootWasRecorded() const noexcept
{
    return recorded_;
}

// uses-cert: stamp GOLD EB4D-6E64-505E-C5A4
GuardAction BootLoopGuard::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD B939-F9ED-C897-62F0
std::expected<void, HistoryError> BootLoopGuard::historyError() const noexcept
{
    return historyError_;
}

/// Reaching the limit sends the boot to the safe image and starts the count
/// over; any other abnormal boot adds one to the count.
// uses-cert: stamp GOLD D79A-F111-3608-7D1B
void BootLoopGuard::decideAbnormalBoot(std::uint8_t count) noexcept
{
    const bool reachesLimit = count + 1 >= maxAbnormal_;
    action_ = reachesLimit ? GuardAction::GoToSafe : GuardAction::ContinueBoot;
    const std::uint8_t next = reachesLimit
                                  ? std::uint8_t{0}
                                  : static_cast<std::uint8_t>(count + 1);
    storeCount(next);
}

// uses-cert: stamp GOLD BF51-C982-7304-3293
void BootLoopGuard::storeCount(std::uint8_t count) noexcept
{
    const auto written = history_.storeAbnormalCount(count);
    if (!written.has_value()) {
        recordFailure(written.error());
    }
}

/// Keeps the first failure of the boot: a later success never hides it.
// uses-cert: stamp GOLD 1ABE-E6B8-9213-2B45
void BootLoopGuard::recordFailure(HistoryError error) noexcept
{
    if (historyError_.has_value()) {
        historyError_ = std::unexpected(error);
    }
}

}  // namespace boot
