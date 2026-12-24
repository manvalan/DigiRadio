// uses-cert: stamp-file GOLD C867-64B1-A978-FFC4
/// @file
/// The stop of a person.
#include "composition/listen_stopper.hpp"

namespace composition {

// uses-cert: stamp GOLD 17E2-7897-68E6-C91A
ListenStopper::ListenStopper(const StopPorts& ports) noexcept
    : ports_{ports}
{
}

std::expected<api::ListenStopped, platform::PlatformError>
// uses-cert: stamp GOLD 768F-E998-9AEA-FC08
ListenStopper::stop(commands::Channel channel, core::Instant<core::ms> now)
{
    if (!ports_.dispatcher.token(commands::CommandId::AnalogOff, channel)) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    ports_.starter.forget();
    if (ports_.control.state(now).state != power::AnalogState::Off) {
        ports_.quiet.begin({power::OffCause::Person, channel}, now);
        return api::ListenStopped::Stopping;
    }
    const platform::PlatformStatus off = ports_.dispatcher.handleAnalog(
        commands::CommandId::AnalogOff, channel, ports_.control, now);
    if (!off) {
        return std::unexpected(off.error());
    }
    return api::ListenStopped::AlreadyOff;
}

}  // namespace composition
