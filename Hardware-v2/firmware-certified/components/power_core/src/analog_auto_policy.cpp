// uses-cert: stamp-file GOLD 8C27-C930-5D49-1FC0
/// @file
/// Rules of the automatic power-on of the analog domain.
#include "power/analog_auto_policy.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 8094-4752-64F5-A0A4
platform::PlatformStatus AnalogAutoPolicy::markBootComplete(
    core::Instant<core::ms> now) noexcept
{
    if (!marked_) {
        mark_ = now;
        marked_ = true;
    }
    return {};
}

// uses-cert: stamp GOLD D632-822D-A426-90ED
bool AnalogAutoPolicy::mayAutoEnable(core::Instant<core::ms> now) const
{
    return !parts_.preset.spent() && mayAlarmEnable(now);
}

// uses-cert: stamp GOLD B1E0-1032-0C6B-D7CC
bool AnalogAutoPolicy::mayAlarmEnable(core::Instant<core::ms> now) const
{
    // The delay comes first: during the boot the preference is not read.
    return delayElapsed(now)
        && parts_.preference.current() == AutoPreference::On
        && !parts_.charge.failure() && !parts_.gate.otaLocked()
        && parts_.guard == boot::GuardAction::ContinueBoot;
}

// uses-cert: stamp GOLD D52D-A22D-03A1-4058
bool AnalogAutoPolicy::delayElapsed(core::Instant<core::ms> now) const noexcept
{
    return marked_ && now - mark_.load() >= kAnalogAutoDelay;
}

}  // namespace power
