// uses-cert: stamp-file GOLD 867A-C528-D2D4-1FE7
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

// uses-cert: stamp GOLD 20A1-443A-8EDD-A6EC
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 366C-3893-0124-ED33
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::start(
    const std::optional<svc::TuneTarget>& target, commands::Channel channel,
    core::Instant<core::ms> now)
{
    const std::lock_guard held{mutex_};
    if (const auto admitted = admit(); !admitted) {
        return std::unexpected(admitted.error());
    }
    ports_.quiet.playAsked();
    return raise(target, channel, now);
}

// uses-cert: stamp GOLD E186-29D9-A246-C420
std::expected<void, platform::PlatformError> ListenStarter::admit()
    const noexcept
{
    if (restarting()) {
        return std::unexpected(platform::PlatformError::RestartPending);
    }
    // Before the holds are lifted: a cut that failed must not reopen.
    if (ports_.battery.holdsAnalog()) {
        return std::unexpected(platform::PlatformError::BatteryCritical);
    }
    return {};
}

// uses-cert: stamp GOLD 7122-92A1-466A-8690
std::expected<api::ListenStart, platform::PlatformError> ListenStarter::raise(
    const std::optional<svc::TuneTarget>& target, commands::Channel channel,
    core::Instant<core::ms> now)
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
    expect(target, channel);
    return api::ListenStart::Starting;
}

// uses-cert: stamp GOLD 1467-ABC0-B6CA-7BA4
void ListenStarter::listened(commands::Channel channel)
{
    const std::lock_guard held{mutex_};
    preferListening(channel);
}

// uses-cert: stamp GOLD 2CAD-A364-0281-C191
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

// uses-cert: stamp GOLD F384-56FA-C1C3-6222
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    asker_.reset();
}

// uses-cert: stamp GOLD C12F-C77C-A936-6AD1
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

// uses-cert: stamp GOLD AA31-0C09-1097-5845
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

// uses-cert: stamp GOLD 32C1-3919-8F16-F782
bool ListenStarter::restarting() const noexcept
{
    return ports_.restart.pending() == core::RestartPending::Yes;
}

}  // namespace composition
