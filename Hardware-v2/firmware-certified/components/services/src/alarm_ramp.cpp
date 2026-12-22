// uses-cert: stamp-file GOLD CB1C-3B02-F862-B8A3
/// @file
/// Linear fade-in in dB.

#include "svc/alarm_ramp.hpp"

#include <algorithm>

#include "svc/alarm_constants.hpp"

namespace svc {

// uses-cert: stamp GOLD 4DD0-C294-87B8-7662
core::VolumeLevel rampLevel(core::VolumeLevel target,
                            core::Delay<core::ms> elapsed,
                            FadeIn fade) noexcept
{
    const auto ramp = core::convertTo<core::ms>(fade.value());
    if (elapsed >= ramp || target <= kAlarmRampStart) {
        return target;
    }
    const core::Level<core::ddB> span =
        target.value() - kAlarmRampStart.value();
    const auto risen = static_cast<core::ddB::Rep>(
        span.value() * std::max<core::ms::Rep>(elapsed.value(), 0) /
        ramp.value());
    const auto wholeRisen = core::convertTo<core::ddB>(
        core::truncateTo<core::dB>(core::Level<core::ddB>{risen}));
    // Between the start and the target: the level is in the volume range.
    return *core::VolumeLevel::make(kAlarmRampStart.value() + wholeRisen);
}

}  // namespace svc
