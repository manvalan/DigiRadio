// uses-cert: stamp-file GOLD 4C99-1194-89BB-B3DF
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

// uses-cert: stamp GOLD 7EB3-FA79-56BC-B7D8
BootLoopGuard::BootLoopGuard(IResetHistory& history,
                             std::uint8_t maxAbnormal) noexcept
    : history_(history), maxAbnormal_(maxAbnormal)
{
}

// uses-cert: stamp GOLD 82BE-3BF6-5143-04DB
void BootLoopGuard::recordBoot() noexcept
{
    lastWrite_ = {};
    action_ = GuardAction::ContinueBoot;
    if (isAbnormal(history_.lastReset())) {
        decideAbnormalBoot();
    }
}

// uses-cert: stamp GOLD 0983-DD1F-DADC-4794
void BootLoopGuard::onStable() noexcept
{
    stable_ = true;
    if (history_.abnormalCount() != 0) {
        storeCount(0);
    }
}

/// Whether this boot has been marked stable.
// uses-cert: stamp GOLD B29A-D4F8-2F75-1316
bool BootLoopGuard::hasBeenStable() const noexcept
{
    return stable_;
}

// uses-cert: stamp GOLD 6FCE-2BEE-E77B-C157
GuardAction BootLoopGuard::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD A77A-11AE-2E55-BB61
std::expected<void, HistoryError> BootLoopGuard::historyError() const noexcept
{
    return lastWrite_;
}

// uses-cert: stamp GOLD 51DD-30A9-677F-2C27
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

// uses-cert: stamp GOLD 9864-3032-CE82-883A
void BootLoopGuard::storeCount(std::uint8_t count) noexcept
{
    lastWrite_ = history_.storeAbnormalCount(count);
}

}  // namespace boot
