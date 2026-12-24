// uses-cert: stamp-file GOLD A358-1252-556B-5546
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD F224-AA11-272E-4965
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 486F-69F0-1224-1007
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::start(
    const std::optional<svc::TuneTarget>& target, commands::Channel channel,
    core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (restarting()) {
        return std::unexpected(platform::PlatformError::RestartPending);
    }
    ports_.quiet.playAsked();
    const auto found = raise(channel, now);
    if (found == api::ListenStart::Starting) {
        expect(target);
    }
    return found;
}

// uses-cert: stamp GOLD 98A6-B36E-AFB5-EE4C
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

// uses-cert: stamp GOLD 01D1-2EE3-5E46-D386
void ListenStarter::listened(commands::Channel channel)
{
    if (channel != commands::Channel::Http) {
        return;
    }
    const std::lock_guard held{mutex_};
    preferListening();
}

// uses-cert: stamp GOLD 9665-9D9A-22AA-8F78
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

// uses-cert: stamp GOLD 5E65-0F2F-D2C8-CF5F
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    pending_ = false;
}

// uses-cert: stamp GOLD 70B2-7589-B9B5-5A74
void ListenStarter::expect(const std::optional<svc::TuneTarget>& target)
{
    if (target) {
        // The switch-on is under way either way: a target the playback state
        // cannot hold leaves the last station, which then plays.
        static_cast<void>(ports_.lastStation.remember(*target));
    }
    pending_ = true;
}

// uses-cert: stamp GOLD B862-C8D4-52F6-5C73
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

// uses-cert: stamp GOLD 7DD8-EE6A-6529-94EE
bool ListenStarter::restarting() const noexcept
{
    return ports_.restart.pending() == boot::RestartPending::Yes;
}

}  // namespace composition
