// uses-cert: stamp-file GOLD B7D0-3B9B-0840-CFD7
/// @file
/// Continuous analog-on time: restarted by every off and every new power-on.

#include "boot/analog_on_window.hpp"

namespace boot {

// uses-cert: stamp GOLD 656C-CFA3-9430-A869
AnalogSample sampleOf(const IAnalogView& view)
{
    const AnalogState state =
        view.analogOn() ? AnalogState::On : AnalogState::Off;
    return AnalogSample{state, view.powerCycles()};
}

// uses-cert: stamp GOLD DBF4-0367-EAB1-95B0
void AnalogOnWindow::observe(AnalogSample sample, core::Instant<core::ms> now)
{
    const std::lock_guard lock(mutex_);
    if (sample.state == AnalogState::Off) {
        since_.reset();
    } else if (!since_ || sample.powerCycles != powerCycles_) {
        since_ = now;
    }
    powerCycles_ = sample.powerCycles;
}

// uses-cert: stamp GOLD B721-4F58-3FCA-73EF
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
