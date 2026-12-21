// uses-cert: stamp-file GOLD 7EBB-33D7-E86D-59DA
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

// uses-cert: stamp GOLD FE24-7C58-B3D3-A73A
BootLoopGuard::BootLoopGuard(IResetHistory& history,
                             std::uint8_t maxAbnormal) noexcept
    : history_(history), maxAbnormal_(maxAbnormal)
{
}

/// Every boot stores the counter, even unchanged, so that a stored write is
/// the proof of this boot. A counter that cannot be read leaves the boot at
/// the limit, with no write.
// uses-cert: stamp GOLD 927F-01A3-4FDD-42F1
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
    if (isAbnormal(history_.lastReset())) {
        decideAbnormalBoot(counted.value());
    } else {
        storeCount(counted.value());
    }
    recorded_ = historyError_.has_value();
}

/// The count is cleared only when it holds something to clear.
// uses-cert: stamp GOLD 2311-78FD-FD72-B209
void BootLoopGuard::onStable() noexcept
{
    const auto counted = history_.abnormalCount();
    if (!counted.has_value()) {
        recordFailure(counted.error());
    } else if (counted.value() != 0) {
        storeCount(0);
    }
}

/// Whether the counter write of this boot succeeded.
// uses-cert: stamp GOLD AFAF-22EF-040E-020D
bool BootLoopGuard::bootWasRecorded() const noexcept
{
    return recorded_;
}

// uses-cert: stamp GOLD 5DD4-1647-9858-CE54
GuardAction BootLoopGuard::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD 3A59-D405-066A-E9C6
std::expected<void, HistoryError> BootLoopGuard::historyError() const noexcept
{
    return historyError_;
}

/// Reaching the limit sends the boot to the safe image and starts the count
/// over; any other abnormal boot adds one to the count.
// uses-cert: stamp GOLD 95FD-32A2-AFC6-A5C4
void BootLoopGuard::decideAbnormalBoot(std::uint8_t count) noexcept
{
    const bool reachesLimit = count + 1 >= maxAbnormal_;
    action_ = reachesLimit ? GuardAction::GoToSafe : GuardAction::ContinueBoot;
    const std::uint8_t next = reachesLimit
                                  ? std::uint8_t{0}
                                  : static_cast<std::uint8_t>(count + 1);
    storeCount(next);
}

// uses-cert: stamp GOLD 46C0-82D3-AF87-0164
void BootLoopGuard::storeCount(std::uint8_t count) noexcept
{
    const auto written = history_.storeAbnormalCount(count);
    if (!written.has_value()) {
        recordFailure(written.error());
    }
}

/// Keeps the first failure of the boot: a later success never hides it.
// uses-cert: stamp GOLD 256D-7E31-F1DA-5980
void BootLoopGuard::recordFailure(HistoryError error) noexcept
{
    if (historyError_.has_value()) {
        historyError_ = std::unexpected(error);
    }
}

}  // namespace boot
