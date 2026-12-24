// uses-cert: stamp-file GOLD 192D-8453-DE2F-A1A7
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD 8091-CC2A-CA72-3110
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD E8F0-CD93-F3DE-4D9D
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

// uses-cert: stamp GOLD 8AB6-F2DA-7828-AEED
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

// uses-cert: stamp GOLD 3B59-B05E-F5D2-AD9B
void ListenStarter::listened(commands::Channel channel)
{
    if (channel != commands::Channel::Http) {
        return;
    }
    const std::lock_guard held{mutex_};
    preferListening();
}

// uses-cert: stamp GOLD EDA9-3C23-184E-99F5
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

// uses-cert: stamp GOLD 343C-5E99-0A46-9E56
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    pending_ = false;
}

// uses-cert: stamp GOLD 9857-9509-3FEC-89A5
void ListenStarter::expect(const std::optional<svc::TuneTarget>& target)
{
    if (target) {
        // The switch-on is under way either way: a target the playback state
        // cannot hold leaves the last station, which then plays.
        static_cast<void>(ports_.lastStation.remember(*target));
    }
    pending_ = true;
}

// uses-cert: stamp GOLD D667-0232-85B9-FC02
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
