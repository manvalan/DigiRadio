// uses-cert: stamp-file GOLD 857A-3773-1452-A966
/// @file
/// The listening side: the switch-on by listening, the ordered switch-off
/// and the idle switch-off.
#pragma once

#include "commands/command_dispatcher.hpp"
#include "compose/monotonic_millis_clock.hpp"
#include "composition/idle_off_keeper.hpp"
#include "composition/listen_starter.hpp"
#include "composition/listen_stopper.hpp"
#include "composition/quiet_sequence.hpp"
#include "composition/unknown_speaker.hpp"
#include "compose/standby_ledger.hpp"
#include "core/monotonic_clock.hpp"
#include "listen_controls.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/listener_choice.hpp"

namespace firmware {

/// What the idle switch-off reads besides the analog domain.
// uses-cert: stamp GOLD 2F14-9D22-B4A9-6237
struct IdleSources {
    /// The standby every actor uses.
    compose::StandbyLedger& standby;
    /// The last readings of the charger.
    const power::PowerStatusCell& power;
    /// Whether a critical battery holds the domain off.
    const power::BatteryLatch& battery;
    /// Whether an update is being received.
    const boot::IOtaState& update;
};

/// What the listening side is built over. All of it outlives the side.
// uses-cert: stamp GOLD 65B4-EA5E-A440-8FD2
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
    /// Standby, supply, battery and update.
    IdleSources idle;
};

struct AudioSide;
struct PowerStores;

/// The parts of the listening side out of the audio and the power sides.
[[nodiscard]] ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const boot::IOtaState& update) noexcept;

/// The starter, the stopper and the idle keeper over one quiet sequence.
// uses-cert: stamp GOLD 8A03-6BC2-0C73-0368
struct ListenSide {
    /// Builds them; touches nothing.
    explicit ListenSide(const ListenSideParts& parts) noexcept;

    /// Start, stop and view, with the sleep, as the routes take them.
    // uses-cert: stamp GOLD 5AF5-DC0C-A767-1038
    [[nodiscard]] ListenControls controls(svc::ISleepControl& sleep) noexcept
    {
        return {starter, stopper, keeper, sleep};
    }

    /// The clock as the services ask it.
    compose::MonotonicMillisClock clock;
    /// The last station, a choice of the listener.
    svc::LastStationMemory last;
    /// Mute, then switch off; a step of the services loop.
    composition::QuietSequence quiet;
    /// What the listening routes ask; a step of the services loop.
    composition::ListenStarter starter;
    /// The stop of a person.
    composition::ListenStopper stopper;
    /// The speaker state until the Bluetooth side provides it.
    composition::UnknownSpeaker speaker;
    /// The idle switch-off and the listening view; a step of the loop.
    composition::IdleOffKeeper keeper;
};

}  // namespace firmware
