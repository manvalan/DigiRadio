// uses-cert: stamp-file GOLD 3821-415F-7069-48BF
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD 67E3-EB95-C876-E6EE
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           std::uint32_t stabilityWindowMs) noexcept
    : sources_(sources), policy_(stabilityWindowMs)
{
}

// uses-cert: stamp GOLD 2007-A6D9-E44C-6E28
std::expected<void, BootError> ConfirmCycle::step(std::uint32_t nowMs)
{
    if (settled_) {
        return {};
    }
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

// uses-cert: stamp GOLD 2253-4661-70FB-BCA4
HealthSnapshot ConfirmCycle::snapshotAt(std::uint32_t nowMs) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{nowMs, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD 1239-AB44-C5F2-AD9B
std::expected<void, BootError> ConfirmCycle::confirm()
{
    const auto confirmed = sources_.control.confirmRunning();
    if (!confirmed) {
        return std::unexpected(confirmed.error());
    }
    sources_.guard.onStable();
    settled_ = true;
    return {};
}

// uses-cert: stamp GOLD 6073-AAC5-D8DE-649C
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
