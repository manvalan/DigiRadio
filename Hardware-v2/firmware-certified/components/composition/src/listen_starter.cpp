// uses-cert: stamp-file GOLD 2372-2432-303E-4872
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD 4E1B-9A5D-460A-87B8
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD A11A-CB9D-BE81-7FAD
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::start(
    const std::optional<svc::TuneTarget>& target, commands::Channel channel,
    core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (restarting()) {
        return std::unexpected(platform::PlatformError::RestartPending);
    }
    const auto found = raise(channel, now);
    if (found == api::ListenStart::Starting) {
        expect(target);
    }
    return found;
}

// uses-cert: stamp GOLD 27BA-B929-DC11-6A48
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::raise(
    commands::Channel channel, core::Instant<core::ms> now)
{
    const power::AnalogState domain = ports_.control.state(now).state;
    if (domain == power::AnalogState::On) {
        return api::ListenStart::AlreadyOn;
    }
    if (channel != commands::Channel::Http) {
        return std::unexpected(platform::PlatformError::Denied);
    }
    if (domain != power::AnalogState::Settling) {
        const platform::PlatformStatus asked = ports_.dispatcher.handleAnalog(
            commands::CommandId::AnalogOn, channel, ports_.control, now);
        if (!asked) {
            return std::unexpected(asked.error());
        }
    }
    return api::ListenStart::Starting;
}

// uses-cert: stamp GOLD 2D56-9CFE-454C-0E74
void ListenStarter::listened(commands::Channel channel)
{
    if (channel != commands::Channel::Http) {
        return;
    }
    const std::lock_guard held{mutex_};
    preferListening();
}

// uses-cert: stamp GOLD 114F-CCA8-8323-A8B3
void ListenStarter::tick(core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (!pending_) {
        return;
    }
    const power::AnalogState domain = ports_.control.state(now).state;
    if (domain == power::AnalogState::Settling) {
        return;
    }
    pending_ = false;
    if (domain == power::AnalogState::On) {
        preferListening();
    }
}

// uses-cert: stamp GOLD 3A0A-CA6F-1514-DD17
void ListenStarter::expect(const std::optional<svc::TuneTarget>& target)
{
    if (target) {
        // The switch-on is under way either way: a target the playback state
        // cannot hold leaves the last station, which then plays.
        static_cast<void>(ports_.lastStation.remember(*target));
    }
    pending_ = true;
}

// uses-cert: stamp GOLD 3862-6094-115A-28AF
void ListenStarter::preferListening()
{
    if (restarting() ||
        ports_.preference.current() == power::AutoPreference::On) {
        return;
    }
    // A failed write only leaves the radio off at the next start.
    static_cast<void>(ports_.dispatcher.handleAnalogAuto(
        commands::CommandId::AnalogAutoOn, commands::Channel::Http,
        ports_.preference));
}

// uses-cert: stamp GOLD 4714-18ED-D8EB-3333
bool ListenStarter::restarting() const noexcept
{
    return ports_.restart.pending() == boot::RestartPending::Yes;
}

}  // namespace composition
