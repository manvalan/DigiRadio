// uses-cert: stamp-file GOLD D841-1D04-68F3-47DE
/// @file
/// The listening commands with the analog domain off: the switch-on, and the
/// preference stored once it has come up.
#pragma once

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
// uses-cert: stamp GOLD 06DE-042A-EE83-40DF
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
};

/// The starter and the memory it records the requested station in.
// uses-cert: stamp GOLD E16E-6B4C-5DE4-5722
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
