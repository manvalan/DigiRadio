// uses-cert: stamp-file GOLD 75D5-E2AD-8362-3750
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD 518D-67DC-BC8D-E7F4
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 8D2F-0E3C-2072-1D23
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
        expect(target, channel);
    }
    return found;
}

// uses-cert: stamp GOLD 608A-280F-75B1-4B45
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::raise(
    commands::Channel channel, core::Instant<core::ms> now)
{
    const power::AnalogState domain = ports_.control.state(now).state;
    if (domain == power::AnalogState::On) {
        return api::ListenStart::AlreadyOn;
    }
    if (commands::allows(commands::CommandId::AnalogOn, channel) !=
        commands::Verdict::Allowed) {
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

// uses-cert: stamp GOLD 15FD-0FFA-5953-C3E4
void ListenStarter::listened(commands::Channel channel)
{
    const std::lock_guard held{mutex_};
    preferListening(channel);
}

// uses-cert: stamp GOLD 08AD-6E41-BF09-E8FE
void ListenStarter::tick(core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (!asker_) {
        return;
    }
    const power::AnalogState domain = ports_.control.state(now).state;
    if (domain == power::AnalogState::Settling) {
        return;
    }
    const commands::Channel asker = *asker_;
    asker_.reset();
    if (domain == power::AnalogState::On) {
        preferListening(asker);
    }
}

// uses-cert: stamp GOLD A86F-400D-62A5-A9CF
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    asker_.reset();
}

// uses-cert: stamp GOLD 2CC3-C528-3860-28A5
void ListenStarter::expect(const std::optional<svc::TuneTarget>& target,
                           commands::Channel channel)
{
    if (target) {
        // The switch-on is under way either way: a target the playback state
        // cannot hold leaves the last station, which then plays.
        static_cast<void>(ports_.lastStation.remember(*target));
    }
    asker_ = channel;
}

// uses-cert: stamp GOLD 5809-14D7-E106-2797
void ListenStarter::preferListening(commands::Channel channel)
{
    const auto command =
        ports_.dispatcher.token(commands::CommandId::AnalogOn, channel);
    if (!command || restarting() ||
        ports_.preference.current() == power::AutoPreference::On) {
        return;
    }
    // A failed write only leaves the radio off at the next start.
    static_cast<void>(
        ports_.preference.set(*command, power::AutoPreference::On));
}

// uses-cert: stamp GOLD 222F-538C-6F8A-852B
bool ListenStarter::restarting() const noexcept
{
    return ports_.restart.pending() == core::RestartPending::Yes;
}

}  // namespace composition
