// uses-cert: stamp-file GOLD EF0B-03A3-6A87-7E0F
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

/// The site may be asked before the boot is recorded as stable: its answer
/// only tells which window applies, and confirming still needs the record.
// uses-cert: stamp GOLD 7803-6B0C-5DBF-786E
bool ripe(const HealthSnapshot& health, const SelfTestReport& report,
          const ConfirmEvidence& evidence, core::Delay<core::s> window) noexcept
{
    return !hasFault(health, report) && evidence.analogOn >= window
           && isConnected(health) && report.allPassed();
}

}  // namespace

// uses-cert: stamp GOLD FB79-9E78-C370-0223
BootConfirmPolicy::BootConfirmPolicy(
    core::Delay<core::s> analogWindow) noexcept
    : analogWindow_(std::max(analogWindow, kConfirmAnalogWindow))
{
}

// uses-cert: stamp GOLD 3F77-B438-67C8-6EB5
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

// uses-cert: stamp GOLD 579F-230F-5B5C-DEB5
bool BootConfirmPolicy::isReady(const HealthSnapshot& health,
                                const SelfTestReport& report,
                                const ConfirmEvidence& evidence) const noexcept
{
    return meets(health, report, evidence, analogWindow_);
}

// uses-cert: stamp GOLD 70B5-6A4D-3C89-851B
bool BootConfirmPolicy::isReadyToAsk(
    const HealthSnapshot& health, const SelfTestReport& report,
    const ConfirmEvidence& evidence) const noexcept
{
    return ripe(health, report, evidence, kReleaseAnalogWindow);
}

// uses-cert: stamp GOLD 8F0B-2696-F1D3-41DD
core::Delay<core::s> BootConfirmPolicy::windowOf(
    ConsentScope scope) const noexcept
{
    return scope == ConsentScope::Release ? kReleaseAnalogWindow
                                          : analogWindow_;
}

/// The same conditions for both windows: a NotRun check never passes.
// uses-cert: stamp GOLD 2AC0-E2D3-2A2D-922A
bool BootConfirmPolicy::meets(const HealthSnapshot& health,
                              const SelfTestReport& report,
                              const ConfirmEvidence& evidence,
                              core::Delay<core::s> window) const noexcept
{
    return ripe(health, report, evidence, window)
           && evidence.stableWrite == StableWrite::Recorded;
}

}  // namespace boot
