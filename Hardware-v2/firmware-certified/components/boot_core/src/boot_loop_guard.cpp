// uses-cert: stamp-file GOLD 9E59-56AA-8924-7982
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

// uses-cert: stamp GOLD 4638-D008-10F1-51B9
BootLoopGuard::BootLoopGuard(IResetHistory& history,
                             std::uint8_t maxAbnormal) noexcept
    : history_(history), maxAbnormal_(maxAbnormal)
{
}

// uses-cert: stamp GOLD 82AC-D279-D58C-A8F2
void BootLoopGuard::recordBoot() noexcept
{
    lastWrite_ = {};
    action_ = GuardAction::ContinueBoot;
    if (isAbnormal(history_.lastReset())) {
        decideAbnormalBoot();
    }
}

// uses-cert: stamp GOLD 5186-47D3-3DF9-782F
void BootLoopGuard::onStable() noexcept
{
    if (history_.abnormalCount() != 0) {
        storeCount(0);
    }
}

// uses-cert: stamp GOLD 23DA-FFE5-FD19-CD66
GuardAction BootLoopGuard::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD 444D-102B-8264-FE88
std::expected<void, HistoryError> BootLoopGuard::historyError() const noexcept
{
    return lastWrite_;
}

// uses-cert: stamp GOLD ED63-B645-90F1-0F8B
void BootLoopGuard::decideAbnormalBoot() noexcept
{
    const std::uint8_t count = history_.abnormalCount();
    const bool reachesLimit = count + 1 >= maxAbnormal_;
    action_ = reachesLimit ? GuardAction::GoToSafe : GuardAction::ContinueBoot;
    if (reachesLimit) {
        storeCount(0);
    } else {
        storeCount(static_cast<std::uint8_t>(count + 1));
    }
}

// uses-cert: stamp GOLD F4FB-A67A-BE6D-B644
void BootLoopGuard::storeCount(std::uint8_t count) noexcept
{
    lastWrite_ = history_.storeAbnormalCount(count);
}

}  // namespace boot
