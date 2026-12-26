// uses-cert: stamp-file GOLD BA1B-C70E-C6C6-1133
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD C155-0DAE-AF21-95E7
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 7FC7-3E80-412F-7F01
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::start(
    const std::optional<svc::TuneTarget>& target, commands::Channel channel,
    core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (restarting()) {
        return std::unexpected(platform::PlatformError::RestartPending);
    }
    // Before the holds are lifted: a cut that failed must not reopen.
    if (ports_.battery.holdsAnalog()) {
        return std::unexpected(platform::PlatformError::BatteryCritical);
    }
    ports_.quiet.playAsked();
    const auto found = raise(channel, now);
    if (found == api::ListenStart::Starting) {
        expect(target, channel);
    }
    return found;
}

// uses-cert: stamp GOLD 58BD-7700-B792-6B18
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

// uses-cert: stamp GOLD D174-437F-8F5F-EA39
void ListenStarter::listened(commands::Channel channel)
{
    const std::lock_guard held{mutex_};
    preferListening(channel);
}

// uses-cert: stamp GOLD 78F9-C80E-C598-150C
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

// uses-cert: stamp GOLD 4345-BFBD-BC9F-DE82
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    asker_.reset();
}

// uses-cert: stamp GOLD 2D3A-C290-8798-0186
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

// uses-cert: stamp GOLD C680-0BDE-9E5E-4F23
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

// uses-cert: stamp GOLD 588A-4B37-331C-2C98
bool ListenStarter::restarting() const noexcept
{
    return ports_.restart.pending() == core::RestartPending::Yes;
}

}  // namespace composition
