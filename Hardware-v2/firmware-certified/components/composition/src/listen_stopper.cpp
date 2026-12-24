// uses-cert: stamp-file GOLD 791D-D4B6-9889-E42F
/// @file
/// The stop of a person.
#include "composition/listen_stopper.hpp"

namespace composition {

// uses-cert: stamp GOLD 3A50-4039-32B7-05D9
ListenStopper::ListenStopper(const StopPorts& ports) noexcept
    : ports_{ports}
{
}

std::expected<api::ListenStopped, platform::PlatformError>
// uses-cert: stamp GOLD 02C1-BC6B-15C3-7001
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
