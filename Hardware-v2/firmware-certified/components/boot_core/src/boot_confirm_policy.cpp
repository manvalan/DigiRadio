// uses-cert: stamp-file GOLD F7A2-0738-9B71-F0CD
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

// uses-cert: stamp GOLD 8122-B4AA-C5AE-A7D8
BootConfirmPolicy::BootConfirmPolicy(std::uint32_t stabilityWindowMs) noexcept
    : stabilityWindowMs_(
          std::max(stabilityWindowMs, kMinimumStabilityWindowMs))
{
}

// uses-cert: stamp GOLD BACE-2840-32ED-D9D8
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

// uses-cert: stamp GOLD EDD6-2778-E7E2-769D
bool BootConfirmPolicy::isMature(const HealthSnapshot& health) const noexcept
{
    return health.uptimeMs >= stabilityWindowMs_;
}

}  // namespace boot
