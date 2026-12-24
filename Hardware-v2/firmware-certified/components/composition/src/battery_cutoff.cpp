// uses-cert: stamp-file GOLD D6A6-2A82-5A87-F22B
/// @file
/// Acts on a critical battery: mute, then the analog off command.
#include "composition/battery_cutoff.hpp"

namespace composition {

// uses-cert: stamp GOLD 9921-60E2-89FB-0F8E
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

// uses-cert: stamp GOLD C0B6-B502-CB55-1A45
void BatteryCutoff::shutDown(core::Instant<core::ms> now)
{
    if (ports_.update.inProgress() ||
        path_.control.state(now).state == power::AnalogState::Off) {
        return;
    }
    // A mute that fails does not keep the domain powered.
    static_cast<void>(ports_.standby.enter());
    static_cast<void>(path_.dispatcher.cutAnalogForBattery(path_.control));
    static_cast<void>(ports_.sleep.request(svc::SleepStop{}));
}

}  // namespace composition
