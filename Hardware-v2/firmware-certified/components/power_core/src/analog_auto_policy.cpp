// uses-cert: stamp-file GOLD 36BF-C167-26CF-710B
/// @file
/// Rules of the automatic power-on of the analog domain.
#include "power/analog_auto_policy.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 4FF8-057B-216B-B8B5
platform::PlatformStatus AnalogAutoPolicy::markBootComplete(
    core::Instant<core::ms> now) noexcept
{
    if (!marked_) {
        mark_ = now;
        marked_ = true;
    }
    return {};
}

// uses-cert: stamp GOLD E9E7-0C3F-682D-824B
bool AnalogAutoPolicy::mayAutoEnable(core::Instant<core::ms> now) const
{
    return !parts_.preset.spent() && mayAlarmEnable(now);
}

// uses-cert: stamp GOLD 43D5-4F1F-5572-6CA4
bool AnalogAutoPolicy::mayAlarmEnable(core::Instant<core::ms> now) const
{
    // The delay comes first: during the boot the preference is not read.
    return delayElapsed(now)
        && parts_.preference.current() == AutoPreference::On
        && !parts_.charge.failure() && !parts_.gate.otaLocked()
        && parts_.guard == boot::GuardAction::ContinueBoot;
}

// uses-cert: stamp GOLD 882A-B735-2C25-C9D8
bool AnalogAutoPolicy::delayElapsed(core::Instant<core::ms> now) const noexcept
{
    return marked_ && now - mark_.load() >= kAnalogAutoDelay;
}

}  // namespace power
