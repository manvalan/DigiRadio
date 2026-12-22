// uses-cert: stamp-file GOLD 6C85-8212-F81D-691B
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/boot_constants.hpp"
#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD C28E-E656-ECB1-502C
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           core::Delay<core::s> analogWindow) noexcept
    : sources_(sources), policy_(analogWindow)
{
}

/// The checks are read again once per recheck period, not at every poll: the
/// first step always rechecks, then the period is counted from the last one.
// uses-cert: stamp GOLD 4ABA-58ED-D64B-DCAD
void ConfirmCycle::recheckIfDue(core::Instant<core::ms> now)
{
    if (lastRecheck_ && now - *lastRecheck_ < kRecheckPeriod) {
        return;
    }
    sources_.selfTest.recheck();
    lastRecheck_ = now;
}

// uses-cert: stamp GOLD 220F-1644-E55D-6077
std::expected<void, BootError> ConfirmCycle::step(core::Instant<core::ms> now)
{
    observeAnalog(now);
    if (settled_) {
        return {};
    }
    recheckIfDue(now);
    const SelfTestReport selfTest = sources_.selfTest.report();
    const ConfirmDecision decision =
        policy_.evaluate(snapshotAt(now), selfTest, evidenceAt(now));
    if (decision == ConfirmDecision::Confirm) {
        return confirm();
    }
    if (decision == ConfirmDecision::Reject) {
        return reject();
    }
    return {};
}

// uses-cert: stamp GOLD 6D4F-5DC1-03CE-3201
ConfirmEvidence ConfirmCycle::evidenceAt(core::Instant<core::ms> now) const
{
    return ConfirmEvidence{sources_.conditions.window.matured(now),
                           sources_.conditions.consent.consent()};
}

/// Read at every step, settled or not, so that the window shown by the health
/// card never outlives the analog domain.
// uses-cert: stamp GOLD 20A4-39DD-72EC-E538
void ConfirmCycle::observeAnalog(core::Instant<core::ms> now)
{
    sources_.conditions.window.observe(sampleOf(sources_.conditions.analog),
                                       now);
}

// uses-cert: stamp GOLD 7663-90C6-594A-2C6D
HealthSnapshot ConfirmCycle::snapshotAt(core::Instant<core::ms> now) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{now, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD 81D8-8806-7741-96AC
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

// uses-cert: stamp GOLD 6C35-AC3F-F7D4-67DA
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
