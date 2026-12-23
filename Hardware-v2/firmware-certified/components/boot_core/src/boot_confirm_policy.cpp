// uses-cert: stamp-file GOLD 2C86-5EB6-BDE6-75DB
/// @file
/// Rules that turn the health and the self-test into a boot decision.

#include "boot/boot_confirm_policy.hpp"

#include <algorithm>

#include "boot/boot_constants.hpp"

namespace boot {

namespace {

/// A fault that waiting cannot fix: the image must be rejected at once.
// uses-cert: stamp GOLD 39A8-35A8-A552-0FC3
bool hasFault(const HealthSnapshot& health,
              const SelfTestReport& report) noexcept
{
    return health.taskStuck
           || health.historyWrite == HistoryHealth::WriteFailed
           || report.countWith(CheckResult::Failed) > 0;
}

/// Wi-Fi and HTTP are both up; the history itself is checked elsewhere.
// uses-cert: stamp GOLD 7A72-3D54-7CE0-54D4
bool isConnected(const HealthSnapshot& health) noexcept
{
    return health.wifiConnected && health.httpResponding;
}

}  // namespace

// uses-cert: stamp GOLD 1842-0C28-4AB6-CBF0
BootConfirmPolicy::BootConfirmPolicy(
    core::Delay<core::s> analogWindow) noexcept
    : analogWindow_(std::max(analogWindow, kConfirmAnalogWindow))
{
}

// uses-cert: stamp GOLD 284A-A655-FD8F-BE4F
ConfirmDecision BootConfirmPolicy::evaluate(
    const HealthSnapshot& health, const SelfTestReport& report,
    const ConfirmEvidence& evidence) const noexcept
{
    if (hasFault(health, report)) {
        return ConfirmDecision::Reject;
    }
    if (isReady(health, report, evidence)
        && evidence.consent == ConfirmConsent::Granted) {
        return ConfirmDecision::Confirm;
    }
    return ConfirmDecision::Wait;
}

// uses-cert: stamp GOLD A414-C7CC-0658-67EA
bool BootConfirmPolicy::isReady(const HealthSnapshot& health,
                                const SelfTestReport& report,
                                const ConfirmEvidence& evidence) const noexcept
{
    return !hasFault(health, report) && evidence.analogOn >= analogWindow_
           && evidence.stableWrite == StableWrite::Recorded
           && isConnected(health) && report.allPassed()
           && report.confirmHold() == ConfirmHold::None;
}

}  // namespace boot
