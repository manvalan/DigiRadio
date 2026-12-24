// uses-cert: stamp-file GOLD D93F-B817-7397-8515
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
#include "svc/sleep_ports.hpp"

namespace composition {

/// What the stopper acts through. All of it outlives the stopper.
// uses-cert: stamp GOLD C178-57B1-E867-07E2
struct StopPorts {
    /// Forgets the switch-on still settling.
    ListenStarter& starter;
    /// Mutes, then switches off.
    QuietSequence& quiet;
    /// Says which channels may switch off.
    const commands::CommandDispatcher& dispatcher;
    /// The analog domain.
    power::IAnalogControl& control;
    /// The sleep timer a stop ends.
    svc::ISleepControl& sleep;
};

/// Stops for the routes and the keys.
// uses-cert: stamp GOLD 1CEE-2242-8BEB-B68D
class ListenStopper final : public api::IListenStop {
public:
    /// Takes the ports; touches nothing.
    explicit ListenStopper(const StopPorts& ports) noexcept;

    /// Denied for a channel that may not switch off. With the domain off
    /// the command still runs, so the preference is Off and the boot preset
    /// over: AlreadyOff. Otherwise Stopping. Either way a running sleep
    /// timer ends.
    [[nodiscard]] std::expected<api::ListenStopped, platform::PlatformError>
    stop(commands::Channel channel, core::Instant<core::ms> now) override;

private:
    /// Ends the sleep timer, after the mute: its volume goes back unheard.
    void forgetSleep();

    StopPorts ports_;
};

}  // namespace composition
