// uses-cert: stamp-file GOLD 9EFD-D4B8-33D0-7D78
/// @file
/// Continuous analog-on time: restarted by every off, every new power-on and
/// every restart().

#include "boot/analog_on_window.hpp"

namespace boot {

// uses-cert: stamp GOLD 4498-52B9-EFCD-B4E4
AnalogSample sampleOf(const IAnalogView& view)
{
    const AnalogState state =
        view.analogOn() ? AnalogState::On : AnalogState::Off;
    return AnalogSample{state, view.powerEpoch()};
}

// uses-cert: stamp GOLD 90FA-EDF2-B73A-7F35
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

// uses-cert: stamp GOLD 67A3-0A5F-6122-A0A8
void AnalogOnWindow::restart()
{
    const std::lock_guard lock(mutex_);
    since_.reset();
}

// uses-cert: stamp GOLD E8D5-3551-3300-FD67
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
