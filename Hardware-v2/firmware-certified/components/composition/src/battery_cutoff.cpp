// uses-cert: stamp-file GOLD FFA4-4D60-34D0-7A6B
/// @file
/// Acts on a critical battery: mute, then the analog off command.
#include "composition/battery_cutoff.hpp"

#include "power/shutdown_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD 391E-7C99-C170-896C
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

// uses-cert: stamp GOLD 82C6-1AFB-B5A2-94F3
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
    switchOffIfDue(state, now);
}

// uses-cert: stamp GOLD A099-D3A4-25B1-4E5C
void BatteryCutoff::switchOffIfDue(power::BatteryState state,
                                   core::Instant<core::ms> now)
{
    if (!orderly_.has_value()) {
        return;
    }
    policy_.observe(state, gate(now), now);
    if (policy_.verdict(now) == power::ShutdownVerdict::ShutDown) {
        orderly_->run(power::ShutdownCause::BatteryCritical);
    }
}

// uses-cert: stamp GOLD D7FF-ACB8-EE4D-C51E
power::ShutdownGate BatteryCutoff::gate(core::Instant<core::ms> now) const
{
    const bool young = ports_.shutdown->image.runningState() ==
            boot::BootImageState::PendingVerify &&
        now.fromOrigin() < power::kTrialShutdownGuard;
    return ports_.update.inProgress() || young ? power::ShutdownGate::Closed
                                               : power::ShutdownGate::Open;
}

// uses-cert: stamp GOLD B149-7D29-10C9-5519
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
