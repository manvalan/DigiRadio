// uses-cert: stamp-file GOLD F105-5E70-E5B9-C53D
/// @file
/// Acts on a critical battery: mute, then the analog off command.
#include "composition/battery_cutoff.hpp"

namespace composition {

// uses-cert: stamp GOLD 721C-84F7-2F8F-F964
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

// uses-cert: stamp GOLD AA57-3BAF-6307-9B43
void BatteryCutoff::shutDown(core::Instant<core::ms> now)
{
    if (ports_.update.inProgress() ||
        path_.control.state(now).state == power::AnalogState::Off) {
        return;
    }
    // Held before the cut: a standby whose cut fails stays silent.
    ports_.standbyHold.hold();
    // A mute that fails does not keep the domain powered.
    static_cast<void>(ports_.standby.enter());
    static_cast<void>(path_.dispatcher.cutAnalogForBattery(path_.control));
    static_cast<void>(ports_.sleep.request(svc::SleepStop{}));
}

}  // namespace composition
