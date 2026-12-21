// uses-cert: stamp-file GOLD 0262-83AD-545A-DFBD
/// @file
/// Rules of the automatic power-on of the analog domain.
#include "power/analog_auto_policy.hpp"

#include "power/power_constants.hpp"

namespace power {

// uses-cert: stamp GOLD 3C66-B842-29DE-5B37
platform::PlatformStatus AnalogAutoPolicy::markBootComplete(
    std::uint32_t nowMs) noexcept
{
    if (!marked_) {
        markMs_ = nowMs;
        marked_ = true;
    }
    return {};
}

// uses-cert: stamp GOLD FB22-3464-CB43-7B7D
bool AnalogAutoPolicy::mayAutoEnable(std::uint32_t nowMs) const
{
    // The delay comes first: during the boot the preference is not read.
    return delayElapsed(nowMs)
        && preference_.current() == AutoPreference::On
        && !charge_.failure() && !gate_.otaLocked()
        && guard_ == GuardState::Normal;
}

// uses-cert: stamp GOLD 089B-EE9A-31B4-4E76
bool AnalogAutoPolicy::delayElapsed(std::uint32_t nowMs) const noexcept
{
    if (!marked_) {
        return false;
    }
    const std::uint32_t elapsed = nowMs - markMs_;
    return elapsed >= kAnalogAutoDelayMs && elapsed <= kMaxElapsedMs;
}

}  // namespace power
