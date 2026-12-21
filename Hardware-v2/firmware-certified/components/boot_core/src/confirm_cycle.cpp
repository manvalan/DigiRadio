// uses-cert: stamp-file GOLD AE08-7483-D56A-18FB
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/boot_constants.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD AFB9-32A6-8AB4-65B9
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           std::uint32_t stabilityWindowMs) noexcept
    : sources_(sources), policy_(stabilityWindowMs)
{
}

/// The checks are read again once per recheck period, not at every poll: the
/// first step always rechecks, then the period is counted from the last one.
// uses-cert: stamp GOLD 2714-3EB2-9C84-12AA
void ConfirmCycle::recheckIfDue(std::uint32_t nowMs)
{
    if (lastRecheckMs_ && nowMs - *lastRecheckMs_ < kRecheckPeriodMs) {
        return;
    }
    sources_.selfTest.recheck();
    lastRecheckMs_ = nowMs;
}

// uses-cert: stamp GOLD 9F07-F2A7-D1FA-0247
std::expected<void, BootError> ConfirmCycle::step(std::uint32_t nowMs)
{
    if (settled_) {
        return {};
    }
    recheckIfDue(nowMs);
    const SelfTestReport selfTest = sources_.selfTest.report();
    const ConfirmDecision decision =
        policy_.evaluate(snapshotAt(nowMs), selfTest);
    if (decision == ConfirmDecision::Confirm) {
        return confirm();
    }
    if (decision == ConfirmDecision::Reject) {
        return reject();
    }
    return {};
}

// uses-cert: stamp GOLD 72A3-7E12-BA99-9787
HealthSnapshot ConfirmCycle::snapshotAt(std::uint32_t nowMs) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{nowMs, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD 140C-7E9F-45AB-429B
std::expected<void, BootError> ConfirmCycle::confirm()
{
    const auto outcome = sources_.control.confirmRunning();
    if (!outcome) {
        return std::unexpected(outcome.error());
    }
    sources_.guard.onStable();
    settled_ = true;
    return {};
}

// uses-cert: stamp GOLD BAB2-CDBD-76D9-E2D1
std::expected<void, BootError> ConfirmCycle::reject()
{
    const auto rejected = sources_.control.rejectRunning();
    if (!rejected) {
        return std::unexpected(rejected.error());
    }
    settled_ = true;
    return {};
}

}  // namespace boot
