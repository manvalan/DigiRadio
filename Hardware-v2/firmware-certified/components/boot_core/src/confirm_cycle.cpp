// uses-cert: stamp-file GOLD 9A6C-7119-E82B-F9CF
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/boot_constants.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD 60E8-F5FC-66A4-EB49
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           core::Delay<core::s> analogWindow) noexcept
    : sources_(sources), policy_(analogWindow)
{
}

/// The checks are read again once per recheck period, not at every poll: the
/// first step always rechecks, then the period is counted from the last one.
// uses-cert: stamp GOLD 6B1B-9FB6-9836-A869
void ConfirmCycle::recheckIfDue(core::Instant<core::ms> now)
{
    if (lastRecheck_ && now - *lastRecheck_ < kRecheckPeriod) {
        return;
    }
    sources_.selfTest.recheck();
    lastRecheck_ = now;
}

/// The site is asked after the decision, with the progress released: a slow
/// answer does not hold the route, and the consent it gives is used by the
/// next step.
// uses-cert: stamp GOLD AF3C-605B-1916-B273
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
// uses-cert: stamp GOLD 7078-5ADE-0BA6-9FDB
std::expected<void, BootError> ConfirmCycle::decide(
    core::Instant<core::ms> now)
{
    const auto held = sources_.conditions.progress.hold();
    return act(judge(now));
}

/// Publishes the checks and whether the consent may be given, and returns
/// the decision.
// uses-cert: stamp GOLD 8745-47FA-86FA-86A4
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

/// A confirmed image is left alone: there is nothing to confirm, and a
/// rejection would not be a rollback. Its faults are only published.
// uses-cert: stamp GOLD FE9D-B2DC-EEA0-A30D
std::expected<void, BootError> ConfirmCycle::act(ConfirmDecision decision)
{
    if (sources_.conditions.progress.stage() == ConfirmStage::Confirmed) {
        return {};
    }
    if (decision == ConfirmDecision::Confirm) {
        return confirm();
    }
    if (decision == ConfirmDecision::Reject) {
        return reject();
    }
    return {};
}

// uses-cert: stamp GOLD 9ABA-097C-C45B-B61F
ConfirmEvidence ConfirmCycle::evidenceAt(core::Instant<core::ms> now) const
{
    return ConfirmEvidence{sources_.conditions.window.matured(now),
                           sources_.conditions.consent.consent(),
                           sources_.conditions.stability.write()};
}

/// The hour counts only while the analog domain is on and the peripherals
/// have passed: anything else, also a stale or missing pass, drops it.
// uses-cert: stamp GOLD C61C-38C7-F096-61AA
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
// uses-cert: stamp GOLD 6A08-9105-7057-E478
void ConfirmCycle::observeAnalog(core::Instant<core::ms> now)
{
    sources_.conditions.window.observe(sampleOf(sources_.conditions.analog),
                                       now);
}

// uses-cert: stamp GOLD CE5F-EB75-4B65-2014
HealthSnapshot ConfirmCycle::snapshotAt(core::Instant<core::ms> now) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{now, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD 592B-8A47-14D4-875E
std::expected<void, BootError> ConfirmCycle::confirm()
{
    const auto outcome = sources_.control.confirmRunning();
    if (!outcome) {
        return std::unexpected(outcome.error());
    }
    settled_ = true;
    return {};
}

/// One attempt for each boot: when the rollback fails, with no image to go
/// back to, asking again would fail and log at every step. A rejection that
/// fails settles the cycle too, is published for the health card and asks for
/// the one restart of a trial image. The board is silenced before the
/// rollback, which reboots from inside the call when it succeeds; a restart
/// after a failed one silences it again, and both are idempotent.
// uses-cert: stamp GOLD 13F6-ED90-4A3A-269A
std::expected<void, BootError> ConfirmCycle::reject()
{
    settled_ = true;
    sources_.conditions.rejectRestart.silence();
    const auto rejected = sources_.control.rejectRunning();
    if (!rejected) {
        sources_.conditions.progress.publishRejectFailure();
        sources_.conditions.rejectRestart.restartOnce(sources_.control);
        return std::unexpected(rejected.error());
    }
    return {};
}

}  // namespace boot
