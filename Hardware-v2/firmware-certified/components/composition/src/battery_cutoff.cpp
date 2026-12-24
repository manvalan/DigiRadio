// uses-cert: stamp-file GOLD C2EE-BB1D-303A-D695
/// @file
/// Acts on a critical battery: mute, then the analog off command.
#include "composition/battery_cutoff.hpp"

namespace composition {

// uses-cert: stamp GOLD 0251-1D46-58D5-49D8
void BatteryCutoff::apply(
    const power::PowerStatus& status, core::Instant<core::ms> now)
{
    const power::BatteryState state = watch_.observe(status, now);
    listeners_.latch.note(state);
    if (listeners_.observer != nullptr) {
        listeners_.observer->onBattery(state);
    }
    if (state == power::BatteryState::Critical) {
        shutDown(now);
    }
}

// uses-cert: stamp GOLD 54EA-30FF-3036-105B
void BatteryCutoff::shutDown(core::Instant<core::ms> now)
{
    if (ports_.update.inProgress() ||
        path_.control.state(now).state == power::AnalogState::Off) {
        return;
    }
    // A mute that fails does not keep the domain powered.
    static_cast<void>(ports_.standby.enter());
    static_cast<void>(path_.dispatcher.cutAnalogForBattery(path_.control));
}

}  // namespace composition
