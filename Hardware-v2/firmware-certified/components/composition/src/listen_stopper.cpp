// uses-cert: stamp-file GOLD E669-2D76-8DE3-117F
/// @file
/// The stop of a person.
#include "composition/listen_stopper.hpp"

namespace composition {

// uses-cert: stamp GOLD 069C-B4BD-4688-D5C6
ListenStopper::ListenStopper(const StopPorts& ports) noexcept
    : ports_{ports}
{
}

std::expected<api::ListenStopped, platform::PlatformError>
// uses-cert: stamp GOLD 922C-92CA-3F7A-A160
ListenStopper::stop(commands::Channel channel, core::Instant<core::ms> now)
{
    if (!ports_.dispatcher.token(commands::CommandId::AnalogOff, channel)) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    ports_.starter.forget();
    if (ports_.control.state(now).state != power::AnalogState::Off) {
        ports_.quiet.begin({power::OffCause::Person, channel}, now);
        forgetSleep();
        return api::ListenStopped::Stopping;
    }
    const platform::PlatformStatus off = ports_.dispatcher.handleAnalog(
        commands::CommandId::AnalogOff, channel, ports_.control, now);
    if (!off) {
        return std::unexpected(off.error());
    }
    forgetSleep();
    return api::ListenStopped::AlreadyOff;
}

// uses-cert: stamp GOLD 7799-CD0E-A7BD-8921
void ListenStopper::forgetSleep()
{
    static_cast<void>(ports_.sleep.request(svc::SleepStop{}));
}

}  // namespace composition
