// uses-cert: stamp-file GOLD 8576-BC43-766B-9414
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/boot_constants.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD 3A4B-4B9C-180B-4F8C
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           core::Delay<core::s> analogWindow) noexcept
    : sources_(sources), policy_(analogWindow)
{
}

/// The checks are read again once per recheck period, not at every poll: the
/// first step always rechecks, then the period is counted from the last one.
// uses-cert: stamp GOLD 58B9-9371-C5FF-B05C
void ConfirmCycle::recheckIfDue(core::Instant<core::ms> now)
{
    if (lastRecheck_ && now - *lastRecheck_ < kRecheckPeriod) {
        return;
    }
    sources_.selfTest.recheck();
    lastRecheck_ = now;
}

/// The site is asked after the decision: its answer counts from the next
/// step. The hook takes the progress itself, so it is asked once decide()
/// has released it.
// uses-cert: stamp GOLD D50E-C080-6835-0D9E
std::expected<void, BootError> ConfirmCycle::step(core::Instant<core::ms> now)
{
    if (settled_) {
        observeAnalog(now);
        sources_.conditions.progress.publish(ConfirmReadiness::NotReady);
        return {};
    }
    recheckIfDue(now);
    const auto decided = decide(now);
    sources_.conditions.site.askUntilApproved();
    return decided;
}

/// The consent cannot change between its reading and the confirmation: the
/// progress is held for both.
// uses-cert: stamp GOLD 50E4-83F6-1A01-1D49
std::expected<void, BootError> ConfirmCycle::decide(
    core::Instant<core::ms> now)
{
    const auto held = sources_.conditions.progress.hold();
    return act(judge(now));
}

/// Publishes the checks and whether the consent may be given, and returns
/// the decision.
// uses-cert: stamp GOLD DF65-2653-765A-0494
ConfirmDecision ConfirmCycle::judge(core::Instant<core::ms> now)
{
    const SelfTestReport selfTest = sources_.selfTest.report();
    countHour(selfTest, now);
    sources_.conditions.progress.publishChecks(selfTest);
    const HealthSnapshot health = snapshotAt(now);
    const ConfirmEvidence evidence = evidenceAt(now);
    const bool ready = policy_.isReady(health, selfTest, evidence);
    sources_.conditions.progress.publish(ready ? ConfirmReadiness::Ready
                                               : ConfirmReadiness::NotReady);
    return policy_.evaluate(health, selfTest, evidence);
}

// uses-cert: stamp GOLD 86FC-F4A5-91E9-57D2
std::expected<void, BootError> ConfirmCycle::act(ConfirmDecision decision)
{
    if (decision == ConfirmDecision::Confirm) {
        return confirm();
    }
    if (decision == ConfirmDecision::Reject) {
        return reject();
    }
    return {};
}

// uses-cert: stamp GOLD E2ED-8C64-7771-86FD
ConfirmEvidence ConfirmCycle::evidenceAt(core::Instant<core::ms> now) const
{
    return ConfirmEvidence{sources_.conditions.window.matured(now),
                           sources_.conditions.consent.consent(),
                           sources_.conditions.stability.write()};
}

/// The hour counts only while the analog domain is on and the peripherals
/// have passed: anything else, also a stale or missing pass, drops it.
// uses-cert: stamp GOLD 41A6-AEA2-3ADF-6DE3
void ConfirmCycle::countHour(const SelfTestReport& report,
                             core::Instant<core::ms> now)
{
    if (report.result(CheckId::Peripherals) != CheckResult::Passed) {
        sources_.conditions.window.restart();
        return;
    }
    observeAnalog(now);
}

/// Read at every step, settled or not, so that the window shown by the health
/// card never outlives the analog domain.
// uses-cert: stamp GOLD AB2D-82E6-1285-CE34
void ConfirmCycle::observeAnalog(core::Instant<core::ms> now)
{
    sources_.conditions.window.observe(sampleOf(sources_.conditions.analog),
                                       now);
}

// uses-cert: stamp GOLD 9F29-EBE4-8666-234D
HealthSnapshot ConfirmCycle::snapshotAt(core::Instant<core::ms> now) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{now, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD B8B7-B51D-719E-BCC1
std::expected<void, BootError> ConfirmCycle::confirm()
{
    const auto outcome = sources_.control.confirmRunning();
    if (!outcome) {
        return std::unexpected(outcome.error());
    }
    settled_ = true;
    return {};
}

// uses-cert: stamp GOLD 4B60-261B-824D-B601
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
