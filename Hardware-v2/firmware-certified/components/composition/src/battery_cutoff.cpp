// uses-cert: stamp-file GOLD 2691-0810-2A0B-9990
/// @file
/// Acts on a critical battery: mute, then the analog off command.
#include "composition/battery_cutoff.hpp"

#include "power/shutdown_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD EEE3-F4BD-4412-709F
BatteryCutoff::BatteryCutoff(const CutoffPorts& ports,
                             const AnalogOffPath& path,
                             const BatteryListeners& listeners,
                             power::Bq25896& charger) noexcept
    : ports_{ports}, path_{path}, listeners_{listeners}
{
    if (ports.shutdown != nullptr) {
        orderly_.emplace(charger, *ports.shutdown);
    }
}

// uses-cert: stamp GOLD B5FA-F609-4419-EF24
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
    switchOffIfDue(status, state, now);
}

// uses-cert: stamp GOLD 50F5-9B55-239A-F586
void BatteryCutoff::switchOffIfDue(const power::PowerStatus& status,
                                   power::BatteryState state,
                                   core::Instant<core::ms> now)
{
    if (!orderly_.has_value()) {
        return;
    }
    if (status.reading.has_value() &&
        status.reading->vbus == power::VbusPresence::Present) {
        orderly_->reconnect();
    }
    policy_.observe(state, gate(state, now), now);
    if (policy_.verdict(now) == power::ShutdownVerdict::ShutDown) {
        orderly_->run(power::ShutdownCause::BatteryCritical);
    }
}

// uses-cert: stamp GOLD 8A58-D2BA-9361-4D0C
power::ShutdownGate BatteryCutoff::gate(power::BatteryState state,
                                        core::Instant<core::ms> now) const
{
    if (state != power::BatteryState::Critical ||
        ports_.update.inProgress()) {
        return power::ShutdownGate::Closed;
    }
    const boot::BootImageState image =
        ports_.shutdown->image.runningState();
    const bool trusted = image == boot::BootImageState::Valid ||
        (image == boot::BootImageState::PendingVerify &&
         now.fromOrigin() >= power::kTrialShutdownGuard);
    return trusted ? power::ShutdownGate::Open : power::ShutdownGate::Closed;
}

// uses-cert: stamp GOLD 1CD5-F7C7-44C0-79CC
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
