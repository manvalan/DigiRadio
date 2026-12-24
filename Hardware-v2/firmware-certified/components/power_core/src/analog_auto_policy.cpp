// uses-cert: stamp-file GOLD 4FCD-DD06-3C28-8926
/// @file
/// Rules of the automatic power-on of the analog domain.
#include "power/analog_auto_policy.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD E8C2-3F65-5FA1-7A62
platform::PlatformStatus AnalogAutoPolicy::markBootComplete(
    core::Instant<core::ms> now) noexcept
{
    if (!marked_) {
        mark_ = now;
        marked_ = true;
    }
    return {};
}

// uses-cert: stamp GOLD 03DB-3DC7-8467-BAFB
bool AnalogAutoPolicy::mayAutoEnable(core::Instant<core::ms> now) const
{
    return parts_.resume == ResumeRule::Resume
        && !parts_.gate.analogEnabled() && !parts_.preset.spent()
        && mayAlarmEnable(now);
}

// uses-cert: stamp GOLD 1E51-3B01-290E-E054
bool AnalogAutoPolicy::mayAlarmEnable(core::Instant<core::ms> now) const
{
    // The delay comes first: during the boot the preference is not read.
    return delayElapsed(now)
        && parts_.preference.current() == AutoPreference::On
        && !parts_.charge.failure() && !parts_.gate.otaLocked()
        && parts_.guard == boot::GuardAction::ContinueBoot;
}

// uses-cert: stamp GOLD 9E58-906F-3BA1-4ED5
bool AnalogAutoPolicy::delayElapsed(core::Instant<core::ms> now) const noexcept
{
    return marked_ && now - mark_.load() >= kAnalogAutoDelay;
}

}  // namespace power
