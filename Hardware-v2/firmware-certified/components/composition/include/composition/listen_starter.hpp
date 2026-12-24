// uses-cert: stamp-file GOLD C7FE-E645-78D9-D6EC
/// @file
/// A listening command with the analog domain off switches it on; the
/// preference to listen is stored once the domain has come up.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "api/listen_start.hpp"
#include "boot/restart_pending.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/quiet_sequence.hpp"
#include "core/periodic.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"
#include "svc/last_station.hpp"

namespace composition {

/// What the starter acts through. All of it outlives the starter.
// uses-cert: stamp GOLD 5F55-8456-C03C-82E9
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
    const boot::IRestartPending& restart;
};

/// Starts the listening for the routes. The requested station is only
/// recorded: the resume of the saved state tunes it when the domain is up.
/// Routes call it from their task, tick() runs on the services task.
// uses-cert: stamp GOLD F2CE-F47A-4EC8-FD3C
class ListenStarter final : public api::IListenStart,
                            public core::IPeriodic {
public:
    /// Takes the ports; touches nothing.
    explicit ListenStarter(const ListenPorts& ports) noexcept;

    /// RestartPending while the board is about to reboot, with nothing
    /// asked nor recorded and a switch-off still muting left to run.
    /// Otherwise that switch-off is dropped first: the last request of a
    /// person wins. AlreadyOn with the domain on. Otherwise only HTTP may
    /// switch it on (Denied for any other channel); while it settles the
    /// switch-on is not asked again. A refusal is returned and records
    /// nothing.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    start(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms> now) override;

    /// Over HTTP stores the preference On, unless it is already stored.
    void listened(commands::Channel channel) override;

    /// Forgets a switch-on still settling: a stop came, so its preference
    /// is never written.
    void forget();

    /// Stores the preference On when a switch-on asked here has come up;
    /// forgets it, writing nothing, when the domain went back off.
    void tick(core::Instant<core::ms> now) override;

private:
    /// Where the domain stands, switching it on when it is off, as POST
    /// /api/analog/on does: over HTTP only, and not again while it settles.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    raise(commands::Channel channel, core::Instant<core::ms> now);

    /// Keeps the station and waits for the domain to come up.
    void expect(const std::optional<svc::TuneTarget>& target);

    /// Writes the preference On only when it changes, and never while a
    /// restart is pending.
    void preferListening();

    /// Whether the board is about to reboot.
    [[nodiscard]] bool restarting() const noexcept;

    ListenPorts ports_;
    /// A listening command waits for the domain to come up.
    bool pending_{false};
    std::mutex mutex_;
};

}  // namespace composition
