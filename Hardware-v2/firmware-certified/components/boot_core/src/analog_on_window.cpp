// uses-cert: stamp-file GOLD 940E-98B4-A516-34F8
/// @file
/// Continuous analog-on time: restarted by every off and every new power-on.

#include "boot/analog_on_window.hpp"

namespace boot {

// uses-cert: stamp GOLD 4498-52B9-EFCD-B4E4
AnalogSample sampleOf(const IAnalogView& view)
{
    const AnalogState state =
        view.analogOn() ? AnalogState::On : AnalogState::Off;
    return AnalogSample{state, view.powerEpoch()};
}

// uses-cert: stamp GOLD 08A3-6C33-D127-4ACD
void AnalogOnWindow::observe(AnalogSample sample, core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    if (sample.state == AnalogState::Off) {
        since_.reset();
    } else if (!since_ || sample.powerEpoch != powerEpoch_) {
        since_ = now;
    }
    powerEpoch_ = sample.powerEpoch;
}

// uses-cert: stamp GOLD BCA2-A5EA-BC46-9BD0
core::Delay<core::s> AnalogOnWindow::matured(
    core::Instant<core::ms> now) const
{
    const std::lock_guard lock(mutex_);
    if (!since_ || now < *since_) {
        return core::Delay<core::s>{0};
    }
    return core::truncateTo<core::s>(now - *since_);
}

}  // namespace boot
