// uses-cert: stamp-file GOLD C0AA-FB60-29F7-E9B0
/// @file
/// Rules that turn the health and the self-test into a boot decision.

#include "boot/boot_confirm_policy.hpp"

#include <algorithm>

#include "boot/boot_constants.hpp"

namespace boot {

namespace {

/// A fault that waiting cannot fix: the image must be rejected at once.
// uses-cert: stamp GOLD CB81-742E-89F6-9B3A
bool hasFault(const HealthSnapshot& health,
              const SelfTestReport& report) noexcept
{
    return health.taskStuck
           || health.historyWrite == HistoryHealth::WriteFailed
           || report.countWith(CheckResult::Failed) > 0;
}

/// Wi-Fi and HTTP are both up; the history itself is checked elsewhere.
// uses-cert: stamp GOLD A8D3-BE46-CC97-871E
bool isConnected(const HealthSnapshot& health) noexcept
{
    return health.wifiConnected && health.httpResponding;
}

}  // namespace

// uses-cert: stamp GOLD 0F25-5406-A430-0457
BootConfirmPolicy::BootConfirmPolicy(
    core::Delay<core::s> analogWindow) noexcept
    : analogWindow_(std::max(analogWindow, kConfirmAnalogWindow))
{
}

// uses-cert: stamp GOLD 2BD2-8F11-64D9-DA3C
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

// uses-cert: stamp GOLD ADA0-7DB1-1BB2-2476
bool BootConfirmPolicy::isReady(const HealthSnapshot& health,
                                const SelfTestReport& report,
                                const ConfirmEvidence& evidence) const noexcept
{
    return !hasFault(health, report) && evidence.analogOn >= analogWindow_
           && evidence.stableWrite == StableWrite::Recorded
           && isConnected(health) && report.allPassed();
}

}  // namespace boot
