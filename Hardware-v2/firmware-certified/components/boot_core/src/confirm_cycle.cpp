// uses-cert: stamp-file GOLD 952B-E53E-04B1-38A6
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/boot_constants.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD 0E48-B530-14DC-1F88
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           core::Delay<core::s> analogWindow) noexcept
    : sources_(sources), policy_(analogWindow)
{
}

/// The checks are read again once per recheck period, not at every poll: the
/// first step always rechecks, then the period is counted from the last one.
// uses-cert: stamp GOLD CBA9-351D-D52F-427F
void ConfirmCycle::recheckIfDue(core::Instant<core::ms> now)
{
    if (lastRecheck_ && now - *lastRecheck_ < kRecheckPeriod) {
        return;
    }
    sources_.selfTest.recheck();
    lastRecheck_ = now;
}

/// The consent cannot change between its reading and the confirmation: the
/// progress is held for both.
// uses-cert: stamp GOLD F7D6-CF87-1014-DFA3
std::expected<void, BootError> ConfirmCycle::step(core::Instant<core::ms> now)
{
    observeAnalog(now);
    if (settled_) {
        sources_.conditions.progress.publish(ConfirmReadiness::NotReady);
        return {};
    }
    recheckIfDue(now);
    const auto held = sources_.conditions.progress.hold();
    return act(judge(now));
}

/// Publishes the checks and whether the consent may be given, and returns
/// the decision.
// uses-cert: stamp GOLD B2BE-082D-0BF2-8BA3
ConfirmDecision ConfirmCycle::judge(core::Instant<core::ms> now)
{
    const SelfTestReport selfTest = sources_.selfTest.report();
    sources_.conditions.progress.publishChecks(selfTest);
    const HealthSnapshot health = snapshotAt(now);
    const ConfirmEvidence evidence = evidenceAt(now);
    const bool ready = policy_.isReady(health, selfTest, evidence);
    sources_.conditions.progress.publish(ready ? ConfirmReadiness::Ready
                                               : ConfirmReadiness::NotReady);
    return policy_.evaluate(health, selfTest, evidence);
}

// uses-cert: stamp GOLD F00E-AC13-6068-B339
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

// uses-cert: stamp GOLD 9D95-D542-C1E9-CFC2
ConfirmEvidence ConfirmCycle::evidenceAt(core::Instant<core::ms> now) const
{
    return ConfirmEvidence{sources_.conditions.window.matured(now),
                           sources_.conditions.consent.consent(),
                           sources_.conditions.stability.write()};
}

/// Read at every step, settled or not, so that the window shown by the health
/// card never outlives the analog domain.
// uses-cert: stamp GOLD FA6F-D180-9060-24C3
void ConfirmCycle::observeAnalog(core::Instant<core::ms> now)
{
    sources_.conditions.window.observe(sampleOf(sources_.conditions.analog),
                                       now);
}

// uses-cert: stamp GOLD FDFF-A095-C6F9-0B66
HealthSnapshot ConfirmCycle::snapshotAt(core::Instant<core::ms> now) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{now, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD 99F6-F2ED-4AA3-DA2A
std::expected<void, BootError> ConfirmCycle::confirm()
{
    const auto outcome = sources_.control.confirmRunning();
    if (!outcome) {
        return std::unexpected(outcome.error());
    }
    settled_ = true;
    return {};
}

// uses-cert: stamp GOLD E977-DB82-0326-F654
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
