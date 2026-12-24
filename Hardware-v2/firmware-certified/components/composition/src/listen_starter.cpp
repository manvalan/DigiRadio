// uses-cert: stamp-file GOLD D683-3CE0-42CD-7CB9
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD B0AA-D5F9-9C7D-E391
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD D045-9929-3688-8334
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::start(
    const std::optional<svc::TuneTarget>& target, commands::Channel channel,
    core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    const auto found = raise(channel, now);
    if (found == api::ListenStart::Starting) {
        expect(target);
    }
    return found;
}

// uses-cert: stamp GOLD 73EF-48FD-DC27-0034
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

// uses-cert: stamp GOLD B617-9AFB-F4FA-7D9A
void ListenStarter::listened(commands::Channel channel)
{
    if (channel != commands::Channel::Http) {
        return;
    }
    const std::lock_guard held{mutex_};
    preferListening();
}

// uses-cert: stamp GOLD E6F0-33B7-CCE2-E6B7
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

// uses-cert: stamp GOLD 7A66-DF2F-D18E-653B
void ListenStarter::expect(const std::optional<svc::TuneTarget>& target)
{
    if (target) {
        // The switch-on is under way either way: a target the playback state
        // cannot hold leaves the last station, which then plays.
        static_cast<void>(ports_.lastStation.remember(*target));
    }
    pending_ = true;
}

// uses-cert: stamp GOLD 7D54-D78D-0D2C-3F61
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
