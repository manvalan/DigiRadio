// uses-cert: stamp-file GOLD ECBE-0E6C-2DD7-6120
/// @file
/// Rules of the automatic power-on of the analog domain.
#include "power/analog_auto_policy.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 046B-DCC8-CE88-A21C
platform::PlatformStatus AnalogAutoPolicy::markBootComplete(
    core::Instant<core::ms> now) noexcept
{
    if (!marked_) {
        mark_ = now;
        marked_ = true;
    }
    return {};
}

// uses-cert: stamp GOLD 8D9D-0AF3-4FF7-7B23
bool AnalogAutoPolicy::mayAutoEnable(core::Instant<core::ms> now) const
{
    return parts_.resume == ResumeRule::Resume
        && !parts_.gate.analogEnabled() && !parts_.preset.spent()
        && mayAlarmEnable(now);
}

// uses-cert: stamp GOLD 06C2-5368-6AA1-4ED7
bool AnalogAutoPolicy::mayAlarmEnable(core::Instant<core::ms> now) const
{
    // The delay comes first: during the boot the preference is not read.
    return startAllows(now)
        && parts_.preference.current() == AutoPreference::On;
}

// uses-cert: stamp GOLD 529D-A5D6-35FD-391B
bool AnalogAutoPolicy::mayAlarmPowerOn(core::Instant<core::ms> now) const
{
    return startAllows(now) && parts_.battery.readsNormal();
}

// uses-cert: stamp GOLD A260-48EA-6679-57D6
bool AnalogAutoPolicy::startAllows(core::Instant<core::ms> now) const
{
    return delayElapsed(now) && !parts_.charge.failure()
        && !parts_.gate.otaLocked()
        && parts_.guard == boot::GuardAction::ContinueBoot;
}

// uses-cert: stamp GOLD C69F-2800-1F4C-2E8C
bool AnalogAutoPolicy::delayElapsed(core::Instant<core::ms> now) const noexcept
{
    return marked_ && now - mark_.load() >= kAnalogAutoDelay;
}

}  // namespace power
