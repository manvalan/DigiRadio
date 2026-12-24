// uses-cert: stamp-file GOLD 02E3-2DEA-5EF0-3D97
/// @file
/// Rules of the automatic power-on of the analog domain.
#include "power/analog_auto_policy.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 5484-DC8C-F09B-46D3
platform::PlatformStatus AnalogAutoPolicy::markBootComplete(
    core::Instant<core::ms> now) noexcept
{
    if (!marked_) {
        mark_ = now;
        marked_ = true;
    }
    return {};
}

// uses-cert: stamp GOLD 5D97-E47E-CE50-D59F
bool AnalogAutoPolicy::mayAutoEnable(core::Instant<core::ms> now) const
{
    return parts_.resume == ResumeRule::Resume
        && !parts_.gate.analogEnabled() && !parts_.preset.spent()
        && mayAlarmEnable(now);
}

// uses-cert: stamp GOLD DBB2-53EF-F5E3-6F4A
bool AnalogAutoPolicy::mayAlarmEnable(core::Instant<core::ms> now) const
{
    // The delay comes first: during the boot the preference is not read.
    return delayElapsed(now)
        && parts_.preference.current() == AutoPreference::On
        && !parts_.charge.failure() && !parts_.gate.otaLocked()
        && parts_.guard == boot::GuardAction::ContinueBoot;
}

// uses-cert: stamp GOLD D671-2736-87D9-F0F6
bool AnalogAutoPolicy::delayElapsed(core::Instant<core::ms> now) const noexcept
{
    return marked_ && now - mark_.load() >= kAnalogAutoDelay;
}

}  // namespace power
