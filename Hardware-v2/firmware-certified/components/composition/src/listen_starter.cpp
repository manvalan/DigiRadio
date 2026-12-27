// uses-cert: stamp-file GOLD B32F-4777-02B6-E083
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

namespace {

/// The refusal of the alarm for a refusal that admit() gives.
// uses-cert: stamp GOLD A9B7-9974-0E6B-91D3
svc::WakeRefusal refusalOf(platform::PlatformError error) noexcept
{
    switch (error) {
    case platform::PlatformError::RestartPending:
        return svc::WakeRefusal::Restarting;
    case platform::PlatformError::BatteryCritical:
        return svc::WakeRefusal::BatteryCritical;
    default:
        return svc::WakeRefusal::Failed;
    }
}

}  // namespace

// uses-cert: stamp GOLD 5E8C-8D5B-29AA-770A
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 4E62-0BBB-BA28-8451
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

// uses-cert: stamp GOLD 36F6-F0DE-AFB5-CCE2
std::expected<void, svc::WakeRefusal> ListenStarter::wake(
    const std::optional<svc::TuneTarget>& target, core::Instant<core::ms> now)
{
    // No wait and no deadline here: the sequence of the alarm keeps both.
    static_cast<void>(now);
    const std::lock_guard held{mutex_};
    if (const auto admitted = admit(); !admitted) {
        return std::unexpected(refusalOf(admitted.error()));
    }
    // Read, then lifted: a stop that begins in between is lost. The fix
    // (one lock for both) is proposed to the Architect, see
    // sveglie-timer-ora.md, revision of A of PR 337, R3.
    if (ports_.quiet.stopping()) {
        return std::unexpected(svc::WakeRefusal::Stopping);
    }
    ports_.quiet.playAsked();
    if (target) {
        // The resume tunes the last station when the domain is up: it must
        // be the alarm's, or the two would tune against each other.
        static_cast<void>(ports_.lastStation.remember(*target));
    }
    return {};
}

// uses-cert: stamp GOLD 9A46-06CA-491D-BB61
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

// uses-cert: stamp GOLD E28C-3D7C-4ADB-2C41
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

// uses-cert: stamp GOLD E587-037F-F72E-F544
void ListenStarter::listened(commands::Channel channel)
{
    const std::lock_guard held{mutex_};
    preferListening(channel);
}

// uses-cert: stamp GOLD 2C24-D9EF-DB81-2DFB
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

// uses-cert: stamp GOLD 200B-FAD9-8596-F136
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    asker_.reset();
}

// uses-cert: stamp GOLD C640-27DA-B7B6-8EF1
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

// uses-cert: stamp GOLD 1B35-DCF8-874D-323B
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

// uses-cert: stamp GOLD C708-6BF6-98A3-7B44
bool ListenStarter::restarting() const noexcept
{
    return ports_.restart.pending() == core::RestartPending::Yes;
}

}  // namespace composition
