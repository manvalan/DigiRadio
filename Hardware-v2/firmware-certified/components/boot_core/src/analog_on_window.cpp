// uses-cert: stamp-file GOLD 58CE-CF99-C6DA-234C
/// @file
/// Continuous analog-on time: restarted by every off, every new power-on and
/// every restart().

#include "boot/analog_on_window.hpp"

namespace boot {

// uses-cert: stamp GOLD B353-B83D-BC06-3B13
AnalogSample sampleOf(const IAnalogView& view)
{
    const AnalogState state =
        view.analogOn() ? AnalogState::On : AnalogState::Off;
    return AnalogSample{state, view.powerEpoch()};
}

// uses-cert: stamp GOLD FAAF-67B3-7793-E150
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

// uses-cert: stamp GOLD 4601-EFA0-216E-48DD
void AnalogOnWindow::restart()
{
    const std::lock_guard lock(mutex_);
    since_.reset();
}

// uses-cert: stamp GOLD 7DF6-954E-0CAD-5EDF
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
