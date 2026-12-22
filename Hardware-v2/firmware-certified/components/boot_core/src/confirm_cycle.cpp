// uses-cert: stamp-file GOLD D80F-BF62-778F-3BFF
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/boot_constants.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD B0E8-47F6-2C7B-0763
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           core::Delay<core::ms> stabilityWindow) noexcept
    : sources_(sources), policy_(stabilityWindow)
{
}

/// The checks are read again once per recheck period, not at every poll: the
/// first step always rechecks, then the period is counted from the last one.
// uses-cert: stamp GOLD 6347-CD08-56E3-CE96
void ConfirmCycle::recheckIfDue(core::Instant<core::ms> now)
{
    if (lastRecheck_ && now - *lastRecheck_ < kRecheckPeriod) {
        return;
    }
    sources_.selfTest.recheck();
    lastRecheck_ = now;
}

// uses-cert: stamp GOLD BDA5-03BD-A198-468E
std::expected<void, BootError> ConfirmCycle::step(core::Instant<core::ms> now)
{
    if (settled_) {
        return {};
    }
    recheckIfDue(now);
    const SelfTestReport selfTest = sources_.selfTest.report();
    const ConfirmDecision decision =
        policy_.evaluate(snapshotAt(now), selfTest);
    if (decision == ConfirmDecision::Confirm) {
        return confirm();
    }
    if (decision == ConfirmDecision::Reject) {
        return reject();
    }
    return {};
}

// uses-cert: stamp GOLD E3C5-BD6D-EB2C-12C5
HealthSnapshot ConfirmCycle::snapshotAt(core::Instant<core::ms> now) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{now, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD 7A11-F214-08D4-FCBD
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

// uses-cert: stamp GOLD 9293-8E77-BAA3-433B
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
