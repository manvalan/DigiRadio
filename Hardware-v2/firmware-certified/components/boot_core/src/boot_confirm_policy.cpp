// uses-cert: stamp-file GOLD 733A-B8F2-A462-E1F4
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

// uses-cert: stamp GOLD 7EE1-1F0E-A0FF-D016
BootConfirmPolicy::BootConfirmPolicy(
    core::Delay<core::s> analogWindow) noexcept
    : analogWindow_(std::max(analogWindow, kConfirmAnalogWindow))
{
}

// uses-cert: stamp GOLD EBAA-7ACF-824D-3A30
ConfirmDecision BootConfirmPolicy::evaluate(
    const HealthSnapshot& health, const SelfTestReport& report,
    const ConfirmEvidence& evidence) const noexcept
{
    if (hasFault(health, report)) {
        return ConfirmDecision::Reject;
    }
    if (isAllowed(evidence) && isConnected(health) && report.allPassed()) {
        return ConfirmDecision::Confirm;
    }
    return ConfirmDecision::Wait;
}

// uses-cert: stamp GOLD 9D8C-0CA6-982B-8BB5
bool BootConfirmPolicy::isAllowed(
    const ConfirmEvidence& evidence) const noexcept
{
    return evidence.analogOn >= analogWindow_
           && evidence.consent == ConfirmConsent::Granted;
}

}  // namespace boot
