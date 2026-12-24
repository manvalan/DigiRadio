// uses-cert: stamp-file GOLD BFEE-F144-5A58-5D41
/// @file
/// A listening command with the analog domain off switches it on; the
/// preference to listen is stored once the domain has come up.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "api/listen_start.hpp"
#include "commands/command_dispatcher.hpp"
#include "core/periodic.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"
#include "svc/last_station.hpp"

namespace composition {

/// What the starter acts through. All of it outlives the starter.
// uses-cert: stamp GOLD B501-1459-A24E-BD44
struct ListenPorts {
    /// Gives the tokens, so the refusals are those of the analog routes.
    const commands::CommandDispatcher& dispatcher;
    /// The analog domain.
    power::IAnalogControl& control;
    /// The station the resume tunes after a switch-on.
    svc::ILastStation& lastStation;
    /// The stored automatic power-on preference.
    power::IAnalogPreference& preference;
};

/// Starts the listening for the routes. The requested station is only
/// recorded: the resume of the saved state tunes it when the domain is up.
/// Routes call it from their task, tick() runs on the services task.
// uses-cert: stamp GOLD 3823-493F-399F-9149
class ListenStarter final : public api::IListenStart,
                            public core::IPeriodic {
public:
    /// Takes the ports; touches nothing.
    explicit ListenStarter(const ListenPorts& ports) noexcept;

    /// AlreadyOn with the domain on. Otherwise only HTTP may switch it on
    /// (Denied for any other channel); while it settles the switch-on is not
    /// asked again. A refusal is returned and records nothing.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    start(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms> now) override;

    /// Over HTTP stores the preference On, unless it is already stored.
    void listened(commands::Channel channel) override;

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

    /// Writes the preference On only when it changes.
    void preferListening();

    ListenPorts ports_;
    /// A listening command waits for the domain to come up.
    bool pending_{false};
    std::mutex mutex_;
};

}  // namespace composition
