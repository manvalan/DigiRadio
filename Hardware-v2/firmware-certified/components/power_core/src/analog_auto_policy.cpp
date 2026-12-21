// uses-cert: stamp-file GOLD 79D1-B7E9-3CE5-5506
/// @file
/// Rules of the automatic power-on of the analog domain.
#include "power/analog_auto_policy.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 6996-A707-5950-B144
platform::PlatformStatus AnalogAutoPolicy::markBootComplete(
    std::uint32_t nowMs) noexcept
{
    if (!marked_) {
        markMs_ = nowMs;
        marked_ = true;
    }
    return {};
}

// uses-cert: stamp GOLD BCDB-F7FF-C512-2C87
bool AnalogAutoPolicy::mayAutoEnable(std::uint32_t nowMs) const
{
    return !parts_.preset.spent() && mayAlarmEnable(nowMs);
}

// uses-cert: stamp GOLD C2CE-14DB-1F88-2382
bool AnalogAutoPolicy::mayAlarmEnable(std::uint32_t nowMs) const
{
    // The delay comes first: during the boot the preference is not read.
    return delayElapsed(nowMs)
        && parts_.preference.current() == AutoPreference::On
        && !parts_.charge.failure() && !parts_.gate.otaLocked()
        && parts_.guard == boot::GuardAction::ContinueBoot;
}

// uses-cert: stamp GOLD 4284-EAC5-2B5E-5B1D
bool AnalogAutoPolicy::delayElapsed(std::uint32_t nowMs) const noexcept
{
    if (!marked_) {
        return false;
    }
    const std::uint32_t elapsed = nowMs - markMs_;
    return elapsed >= kAnalogAutoDelay.value() && elapsed <= kMaxElapsedMs;
}

}  // namespace power
