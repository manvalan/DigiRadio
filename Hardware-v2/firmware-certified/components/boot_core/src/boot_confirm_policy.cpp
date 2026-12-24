// uses-cert: stamp-file GOLD 7B03-D905-9537-5C4F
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

// uses-cert: stamp GOLD 5E3A-89EC-3779-D705
BootConfirmPolicy::BootConfirmPolicy(
    core::Delay<core::s> analogWindow) noexcept
    : analogWindow_(std::max(analogWindow, kConfirmAnalogWindow))
{
}

// uses-cert: stamp GOLD 9A41-28A3-5476-A230
ConfirmDecision BootConfirmPolicy::evaluate(
    const HealthSnapshot& health, const SelfTestReport& report,
    const ConfirmEvidence& evidence) const noexcept
{
    if (hasFault(health, report)) {
        return ConfirmDecision::Reject;
    }
    if (evidence.consent == ConfirmConsent::Granted &&
        meets(health, report, evidence, windowOf(evidence.scope))) {
        return ConfirmDecision::Confirm;
    }
    return ConfirmDecision::Wait;
}

// uses-cert: stamp GOLD 54EA-FA79-21B9-1D07
bool BootConfirmPolicy::isReady(const HealthSnapshot& health,
                                const SelfTestReport& report,
                                const ConfirmEvidence& evidence) const noexcept
{
    return meets(health, report, evidence, analogWindow_);
}

// uses-cert: stamp GOLD 5E34-0480-8EFC-84EE
bool BootConfirmPolicy::isReadyToAsk(
    const HealthSnapshot& health, const SelfTestReport& report,
    const ConfirmEvidence& evidence) const noexcept
{
    return meets(health, report, evidence, kReleaseAnalogWindow);
}

// uses-cert: stamp GOLD FE89-0F19-3490-9BE6
core::Delay<core::s> BootConfirmPolicy::windowOf(
    ConsentScope scope) const noexcept
{
    return scope == ConsentScope::Release ? kReleaseAnalogWindow
                                          : analogWindow_;
}

/// The same conditions for both windows: a NotRun check never passes.
// uses-cert: stamp GOLD 9473-DE43-F5E3-DD07
bool BootConfirmPolicy::meets(const HealthSnapshot& health,
                              const SelfTestReport& report,
                              const ConfirmEvidence& evidence,
                              core::Delay<core::s> window) const noexcept
{
    return !hasFault(health, report) && evidence.analogOn >= window
           && evidence.stableWrite == StableWrite::Recorded
           && isConnected(health) && report.allPassed();
}

}  // namespace boot
