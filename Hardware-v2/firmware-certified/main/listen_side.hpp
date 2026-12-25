// uses-cert: stamp-file GOLD 71A9-5F8A-390A-00B0
/// @file
/// The listening side: the switch-on by listening, the ordered switch-off
/// and the idle switch-off.
#pragma once

#include "core/restart_pending.hpp"
#include "commands/command_dispatcher.hpp"
#include "compose/monotonic_millis_clock.hpp"
#include "composition/idle_off_keeper.hpp"
#include "composition/listen_starter.hpp"
#include "composition/listen_stopper.hpp"
#include "composition/quiet_sequence.hpp"
#include "compose/standby_ledger.hpp"
#include "core/monotonic_clock.hpp"
#include "listen_controls.hpp"
#include "power/i_analog_control.hpp"
#include "power/i_analog_preference.hpp"
#include "svc/last_station_memory.hpp"
#include "svc/listener_choice.hpp"
#include "svc/sound_hold_port.hpp"
#include "svc/speaker_listening.hpp"

namespace firmware {

/// What the idle switch-off reads besides the analog domain.
// uses-cert: stamp GOLD 2FC2-7477-B198-36E7
struct IdleSources {
    /// The standby every actor uses.
    compose::StandbyLedger& standby;
    /// The last readings of the charger.
    const power::PowerStatusCell& power;
    /// Whether a critical battery holds the domain off.
    const power::BatteryLatch& battery;
    /// Whether an update is being received.
    const boot::IOtaState& update;
    /// What the Bluetooth speaker says.
    const svc::ISpeakerListening& speaker;
};

/// What refuses or holds the sound around a switch.
// uses-cert: stamp GOLD 2F12-E97C-D652-C7ED
struct ListenGuards {
    /// Whether the board is about to reboot.
    const core::IRestartPending& restart;
    /// Holds the sound while the ordered switch-off runs.
    svc::ISoundHold& stopping;
};

/// What the listening side is built over. All of it outlives the side.
// uses-cert: stamp GOLD 7FD0-971E-FB20-C6E3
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
    /// Standby, supply, battery, update and speaker.
    IdleSources idle;
    /// The restart that refuses and the hold of the switch-off.
    ListenGuards guards;
};

struct AudioSide;
struct PowerStores;
struct ServicesViews;

/// The parts of the listening side out of the audio and the power sides.
[[nodiscard]] ListenSideParts listenPartsOf(
    const core::IMonotonicClock& uptime, AudioSide& audio, PowerStores& power,
    const ServicesViews& views) noexcept;

/// The starter, the stopper and the idle keeper over one quiet sequence.
// uses-cert: stamp GOLD D470-3EDF-50C0-62CE
struct ListenSide {
    /// Builds them; touches nothing. The stop ends that sleep.
    ListenSide(const ListenSideParts& parts,
               svc::ISleepControl& sleep) noexcept;

    /// Start, stop and view, with the sleep, as the routes take them.
    // uses-cert: stamp GOLD BB41-A887-5B1F-CBC3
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
    /// The idle switch-off and the listening view; a step of the loop.
    composition::IdleOffKeeper keeper;
};

}  // namespace firmware
