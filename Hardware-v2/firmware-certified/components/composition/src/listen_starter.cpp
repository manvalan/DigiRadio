// uses-cert: stamp-file GOLD CBF1-D927-C173-F325
/// @file
/// The switch-on asked by a listening command and the preference it leaves.

#include "composition/listen_starter.hpp"

namespace composition {

namespace {

/// The refusal of the alarm for a refusal that admit() gives.
// uses-cert: stamp GOLD 4077-CD32-AD09-B5E0
svc::WakeRefusal refusalOf(platform::PlatformError error) noexcept
{
    switch (error) {
    case platform::PlatformError::RestartPending:
        return svc::WakeRefusal::Restarting;
    case platform::PlatformError::BatteryCritical:
        return svc::WakeRefusal::BatteryCritical;
    default:
        // admit() gives no other refusal today; a new one fails the wake.
        return svc::WakeRefusal::Failed;
    }
}

}  // namespace

// uses-cert: stamp GOLD 3E7C-2495-B8A8-3C2D
ListenStarter::ListenStarter(const ListenPorts& ports) noexcept
    : ports_{ports}
{
}

// uses-cert: stamp GOLD 18CC-46F6-EA8F-1F8F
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

// uses-cert: stamp GOLD F8B5-630A-7869-0787
std::expected<void, svc::WakeRefusal> ListenStarter::wake(
    const std::optional<svc::TuneTarget>& target, core::Instant<core::ms> now)
{
    // No wait and no deadline here: the sequence of the alarm keeps both.
    // Nor the station: step 7 of the sequence tunes it, and recording it
    // here would change the choice saved for the person.
    static_cast<void>(target);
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
    return {};
}

// uses-cert: stamp GOLD 785B-A955-95A0-480B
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

// uses-cert: stamp GOLD 6D41-0F48-76A9-8121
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

// uses-cert: stamp GOLD 6AF3-C674-3E87-2460
void ListenStarter::listened(commands::Channel channel)
{
    const std::lock_guard held{mutex_};
    preferListening(channel);
}

// uses-cert: stamp GOLD 013E-F0FC-D943-7F51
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

// uses-cert: stamp GOLD 63A3-1F54-6AC3-9018
void ListenStarter::forget()
{
    const std::lock_guard held{mutex_};
    asker_.reset();
}

// uses-cert: stamp GOLD 5CF1-D588-C4A4-51C3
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

// uses-cert: stamp GOLD 71E8-EEBA-F294-83F0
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

// uses-cert: stamp GOLD 8530-860F-89D5-AF75
bool ListenStarter::restarting() const noexcept
{
    return ports_.restart.pending() == core::RestartPending::Yes;
}

}  // namespace composition
