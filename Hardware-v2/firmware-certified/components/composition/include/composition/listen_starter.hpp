// uses-cert: stamp-file GOLD 8806-40BA-9322-98C4
/// @file
/// A listening command with the analog domain off switches it on; the
/// preference to listen is stored once the domain has come up.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "api/listen_start.hpp"
#include "core/restart_pending.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/quiet_sequence.hpp"
#include "core/periodic.hpp"
#include "power/i_analog_control.hpp"
#include "power/battery_state.hpp"
#include "power/i_analog_preference.hpp"
#include "svc/alarm_wake_ports.hpp"
#include "svc/last_station.hpp"

namespace composition {

/// What the starter acts through. All of it outlives the starter.
// uses-cert: stamp GOLD F9B1-BF20-4029-23EE
struct ListenPorts {
    /// Gives the tokens, so the refusals are those of the analog routes.
    const commands::CommandDispatcher& dispatcher;
    /// The analog domain.
    power::IAnalogControl& control;
    /// The station the resume tunes after a switch-on.
    svc::ILastStation& lastStation;
    /// The stored automatic power-on preference.
    power::IAnalogPreference& preference;
    /// The ordered switch-off a play drops.
    QuietSequence& quiet;
    /// Whether the board is about to reboot.
    const core::IRestartPending& restart;
    /// Whether a critical battery holds the domain off, the same latch the
    /// analog control reads.
    const power::BatteryLatch& battery;
};

/// Starts the listening for the routes. The requested station is only
/// recorded: the resume of the saved state tunes it when the domain is up.
/// Routes call it from their task, tick() runs on the services task.
// uses-cert: stamp GOLD C071-3073-9720-1699
class ListenStarter final : public api::IListenStart,
                            public svc::IAlarmWake,
                            public core::IPeriodic {
public:
    /// Takes the ports; touches nothing.
    explicit ListenStarter(const ListenPorts& ports) noexcept;

    /// RestartPending while the board is about to reboot, and
    /// BatteryCritical while a critical battery holds the domain off, also
    /// with the domain still on: nothing is asked nor recorded, and a
    /// switch-off still muting and the holds of the sound stay. Otherwise
    /// that switch-off is dropped first: the last request of a person wins.
    /// AlreadyOn with the domain on. Otherwise only a channel
    /// that may switch on does it (Denied for any other); while it settles
    /// the switch-on is not asked again. A refusal is returned and records
    /// nothing.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    start(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms> now) override;

    /// Step 6 of the wake of an alarm, the road a play takes: the same
    /// refusals as start, in its order, then Stopping while a person's
    /// switch-off is under way, as the last request wins. Otherwise the
    /// holds are lifted as a play does. Nothing is switched on, the alarm's
    /// supply having done it; the station is left to step 7 of the
    /// sequence; nothing is recorded, neither a station nor a preference.
    [[nodiscard]] std::expected<void, svc::WakeRefusal> wake(
        const std::optional<svc::TuneTarget>& target,
        core::Instant<core::ms> now) override;

    /// From a channel that may switch on, stores the preference On, unless
    /// it is already stored.
    void listened(commands::Channel channel) override;

    /// Forgets a switch-on still settling: a stop came, so its preference
    /// is never written.
    void forget();

    /// Stores the preference On when a switch-on asked here has come up;
    /// forgets it, writing nothing, when the domain went back off.
    void tick(core::Instant<core::ms> now) override;

private:
    /// The refusals a play and an alarm share: a pending restart, then a
    /// critical battery that holds the domain off.
    [[nodiscard]] std::expected<void, platform::PlatformError> admit()
        const noexcept;

    /// Where the domain stands, switching it on when it is off, as POST
    /// /api/analog/on does, and not again while it settles. While it is
    /// starting, the station is kept and the domain awaited.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    raise(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms> now);

    /// Keeps the station and waits for the domain to come up.
    void expect(const std::optional<svc::TuneTarget>& target,
                commands::Channel channel);

    /// Writes the preference On in the name of the channel, only when it
    /// changes, when the channel may switch on and never while a restart is
    /// pending.
    void preferListening(commands::Channel channel);

    /// Whether the board is about to reboot.
    [[nodiscard]] bool restarting() const noexcept;

    ListenPorts ports_;
    /// Who asked the switch-on still waiting for the domain to come up.
    std::optional<commands::Channel> asker_;
    std::mutex mutex_;
};

}  // namespace composition
