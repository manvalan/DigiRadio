// uses-cert: stamp-file GOLD 3B57-DFDE-AC62-6B04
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

// uses-cert: stamp GOLD 202C-6AF3-75A3-557C
BootConfirmPolicy::BootConfirmPolicy(
    core::Delay<core::ms> stabilityWindow) noexcept
    : stabilityWindow_(std::max(stabilityWindow, kMinimumStabilityWindow))
{
}

// uses-cert: stamp GOLD 99DC-4F7F-0C91-3F63
ConfirmDecision BootConfirmPolicy::evaluate(
    const HealthSnapshot& health, const SelfTestReport& report) const noexcept
{
    if (hasFault(health, report)) {
        return ConfirmDecision::Reject;
    }
    if (isMature(health) && isConnected(health) && report.allPassed()) {
        return ConfirmDecision::Confirm;
    }
    return ConfirmDecision::Wait;
}

// uses-cert: stamp GOLD 08CF-12B3-BC02-3545
bool BootConfirmPolicy::isMature(const HealthSnapshot& health) const noexcept
{
    return health.uptime.fromOrigin() >= stabilityWindow_;
}

}  // namespace boot
