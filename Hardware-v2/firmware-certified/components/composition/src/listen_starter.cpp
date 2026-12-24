// uses-cert: stamp-file GOLD 48D6-2AF3-9104-BADA
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD 6648-43D8-60CA-8A87
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 7BC0-B2C1-40AA-C776
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::start(
    const std::optional<svc::TuneTarget>& target, commands::Channel channel,
    core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    ports_.quiet.playAsked();
    const auto found = raise(channel, now);
    if (found == api::ListenStart::Starting) {
        expect(target);
    }
    return found;
}

// uses-cert: stamp GOLD 4560-9F3C-2AE7-0595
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

// uses-cert: stamp GOLD DC73-A423-0B8A-4864
void ListenStarter::listened(commands::Channel channel)
{
    if (channel != commands::Channel::Http) {
        return;
    }
    const std::lock_guard held{mutex_};
    preferListening();
}

// uses-cert: stamp GOLD FB89-EA4B-F5BA-642B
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

// uses-cert: stamp GOLD 90D9-BDD6-7058-C393
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    pending_ = false;
}

// uses-cert: stamp GOLD 3B0A-9054-DB5F-F79E
void ListenStarter::expect(const std::optional<svc::TuneTarget>& target)
{
    if (target) {
        // The switch-on is under way either way: a target the playback state
        // cannot hold leaves the last station, which then plays.
        static_cast<void>(ports_.lastStation.remember(*target));
    }
    pending_ = true;
}

// uses-cert: stamp GOLD D3BE-966F-FA7F-EABC
void ListenStarter::preferListening()
{
    if (ports_.preference.current() == power::AutoPreference::On) {
        return;
    }
    // A failed write only leaves the radio off at the next start.
    static_cast<void>(ports_.dispatcher.handleAnalogAuto(
        commands::CommandId::AnalogAutoOn, commands::Channel::Http,
        ports_.preference));
}

}  // namespace composition
