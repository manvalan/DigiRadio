// uses-cert: stamp-file GOLD 956A-8904-E354-49F1
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/boot_constants.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD 11BF-ECFC-7C76-940E
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           core::Delay<core::s> analogWindow) noexcept
    : sources_(sources), policy_(analogWindow)
{
}

/// The checks are read again once per recheck period, not at every poll: the
/// first step always rechecks, then the period is counted from the last one.
// uses-cert: stamp GOLD 3301-389B-1F41-D325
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
// uses-cert: stamp GOLD 06DE-067B-415B-2F73
std::expected<void, BootError> ConfirmCycle::step(core::Instant<core::ms> now)
{
    observeAnalog(now);
    if (settled_) {
        sources_.conditions.progress.publish(ConfirmReadiness::NotReady);
        return {};
    }
    recheckIfDue(now);
    const auto decided = decide(now);
    sources_.conditions.site.askOnceWhenReady();
    return decided;
}

/// The consent cannot change between its reading and the confirmation: the
/// progress is held for both.
// uses-cert: stamp GOLD A435-CA58-8CA5-2E63
std::expected<void, BootError> ConfirmCycle::decide(
    core::Instant<core::ms> now)
{
    const auto held = sources_.conditions.progress.hold();
    return act(judge(now));
}

/// Publishes the checks and whether the consent may be given, and returns
/// the decision.
// uses-cert: stamp GOLD 3A53-7258-F1A2-CD83
ConfirmDecision ConfirmCycle::judge(core::Instant<core::ms> now)
{
    SelfTestReport selfTest = sources_.selfTest.report();
    keepHold(selfTest);
    sources_.conditions.progress.publishChecks(selfTest);
    const HealthSnapshot health = snapshotAt(now);
    const ConfirmEvidence evidence = evidenceAt(now);
    const bool ready = policy_.isReady(health, selfTest, evidence);
    sources_.conditions.progress.publish(ready ? ConfirmReadiness::Ready
                                               : ConfirmReadiness::NotReady);
    return policy_.evaluate(health, selfTest, evidence);
}

/// The hold is read at every step, so a failure that passes again between
/// two rechecks is kept too.
// uses-cert: stamp GOLD 53BF-E430-4E4A-3564
void ConfirmCycle::keepHold(SelfTestReport& report) noexcept
{
    if (report.confirmHold() == ConfirmHold::ForBoot) {
        hold_ = ConfirmHold::ForBoot;
    }
    if (hold_ == ConfirmHold::ForBoot) {
        report.holdConfirm();
    }
}

// uses-cert: stamp GOLD 1FFF-4B6A-07E4-C858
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

// uses-cert: stamp GOLD D683-8A24-0E6A-A15E
ConfirmEvidence ConfirmCycle::evidenceAt(core::Instant<core::ms> now) const
{
    return ConfirmEvidence{sources_.conditions.window.matured(now),
                           sources_.conditions.consent.consent(),
                           sources_.conditions.stability.write()};
}

/// Read at every step, settled or not, so that the window shown by the health
/// card never outlives the analog domain.
// uses-cert: stamp GOLD 355C-D9C0-AAB1-96DA
void ConfirmCycle::observeAnalog(core::Instant<core::ms> now)
{
    sources_.conditions.window.observe(sampleOf(sources_.conditions.analog),
                                       now);
}

// uses-cert: stamp GOLD A019-201A-D48B-FC16
HealthSnapshot ConfirmCycle::snapshotAt(core::Instant<core::ms> now) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{now, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD D9AE-A187-0BE0-3BC1
std::expected<void, BootError> ConfirmCycle::confirm()
{
    const auto outcome = sources_.control.confirmRunning();
    if (!outcome) {
        return std::unexpected(outcome.error());
    }
    settled_ = true;
    return {};
}

// uses-cert: stamp GOLD 12D7-04F9-13D1-DB65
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
