// uses-cert: stamp-file GOLD 371B-270E-6714-FB27
/// @file
/// The stop of a person: forget the pending switch-on, then the ordered
/// switch-off.
#pragma once

#include <expected>

#include "api/listen_stop.hpp"
#include "commands/command_dispatcher.hpp"
#include "composition/listen_starter.hpp"
#include "composition/quiet_sequence.hpp"
#include "power/i_analog_control.hpp"

namespace composition {

/// What the stopper acts through. All of it outlives the stopper.
// uses-cert: stamp GOLD EE01-EAB7-EDB1-7608
struct StopPorts {
    /// Forgets the switch-on still settling.
    ListenStarter& starter;
    /// Mutes, then switches off.
    QuietSequence& quiet;
    /// Says which channels may switch off.
    const commands::CommandDispatcher& dispatcher;
    /// The analog domain.
    power::IAnalogControl& control;
};

/// Stops for the routes and the keys.
// uses-cert: stamp GOLD 8B02-EE41-695A-7095
class ListenStopper final : public api::IListenStop {
public:
    /// Takes the ports; touches nothing.
    explicit ListenStopper(const StopPorts& ports) noexcept;

    /// Denied for a channel that may not switch off. With the domain off
    /// the command still runs, so the preference is Off and the boot preset
    /// over: AlreadyOff. Otherwise Stopping.
    [[nodiscard]] std::expected<api::ListenStopped, platform::PlatformError>
    stop(commands::Channel channel, core::Instant<core::ms> now) override;

private:
    StopPorts ports_;
};

}  // namespace composition
