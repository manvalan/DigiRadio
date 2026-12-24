// uses-cert: stamp-file GOLD 9212-0D93-1142-8C57
/// @file
/// The listening commands with the analog domain off: the switch-on, and the
/// preference stored once it has come up.
#pragma once

#include "boot/restart_pending.hpp"
#include "commands/command_dispatcher.hpp"
#include "compose/monotonic_millis_clock.hpp"
#include "composition/listen_starter.hpp"
#include "core/monotonic_clock.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/listener_choice.hpp"

namespace firmware {

/// What the listening side is built over. All of it outlives the side.
// uses-cert: stamp GOLD DCD1-D1A4-4717-0A6F
struct ListenSideParts {
    /// Dates the last station.
    const core::IMonotonicClock& uptime;
    /// Records it in the state the resume reads.
    svc::IListenerChoice& choice;
    /// Gives the tokens of the switch-on and of the preference.
    const commands::CommandDispatcher& dispatcher;
    /// The analog domain.
    power::IAnalogControl& control;
    /// The stored automatic power-on preference.
    power::IAnalogPreference& preference;
    /// Whether the board is about to reboot.
    const boot::IRestartPending& restart;
};

/// The starter and the memory it records the requested station in.
// uses-cert: stamp GOLD BA93-72C9-DE22-A14C
struct ListenSide {
    /// Builds them; touches nothing.
    explicit ListenSide(const ListenSideParts& parts) noexcept;

    /// The clock as the services ask it.
    compose::MonotonicMillisClock clock;
    /// The last station, a choice of the listener.
    svc::LastStationMemory last;
    /// What the listening routes ask; a step of the services loop.
    composition::ListenStarter starter;
};

}  // namespace firmware
