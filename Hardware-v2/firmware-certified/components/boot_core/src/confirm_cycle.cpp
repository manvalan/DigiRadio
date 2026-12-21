// uses-cert: stamp-file GOLD A4A4-F43D-2F1C-CDBC
/// @file
/// Confirm cycle: builds the snapshot, asks the policy, applies the answer.

#include "boot/confirm_cycle.hpp"

#include "boot/health_report.hpp"
#include "boot/self_test_report.hpp"

namespace boot {

// uses-cert: stamp GOLD 0211-7849-A036-F6EB
ConfirmCycle::ConfirmCycle(ConfirmSources sources,
                           std::uint32_t stabilityWindowMs) noexcept
    : sources_(sources), policy_(stabilityWindowMs)
{
}

// uses-cert: stamp GOLD 6F62-A043-AAD5-31E7
std::expected<void, BootError> ConfirmCycle::step(std::uint32_t nowMs)
{
    if (settled_) {
        return {};
    }
    sources_.selfTest.recheck();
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

// uses-cert: stamp GOLD 5135-E298-BE0A-98C8
HealthSnapshot ConfirmCycle::snapshotAt(std::uint32_t nowMs) const
{
    const HealthSnapshot current = sources_.health.report().snapshot;
    return HealthSnapshot{nowMs, current.wifiConnected,
                          current.httpResponding, current.taskStuck,
                          current.historyWrite};
}

// uses-cert: stamp GOLD CB2B-4DF8-10D0-086F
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

// uses-cert: stamp GOLD 4EBD-4E5C-6889-28C0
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
