// uses-cert: stamp-file GOLD 2758-41C6-18AC-8C82
/// @file
/// The sleep timer: its mailbox for the route, its run on the services loop
/// and the ordered switch-off at the end of its time.
#pragma once

#include "boot/periodic_compose.hpp"
#include "compose/standby_ledger.hpp"
#include "composition/sleep_off.hpp"
#include "listen_side.hpp"
#include "svc/playback_view.hpp"
#include "svc/sleep_desk.hpp"
#include "svc/sleep_output.hpp"
#include "svc/sleep_runner.hpp"
#include "svc/sound_hold_port.hpp"
#include "svc_shell/sleep_health_part.hpp"
#include "svc/source_ports.hpp"

namespace firmware {

struct AudioSide;

/// What a sleep acts on. All of it outlives the side.
// uses-cert: stamp GOLD B113-09D3-4CEE-9E25
struct SleepSources {
    /// Volume of the DSP, faded at the end.
    svc::IVolume& volume;
    /// The standby every actor uses.
    compose::StandbyLedger& standby;
    /// The analog state, only asked.
    const svc::IAnalogStatus& analog;
    /// The volume the listener chose.
    const svc::IPlaybackView& view;
    /// Holds the sound while the sleep fades.
    svc::ISoundHold& fading;
};

/// The sources of the sleep out of the audio side.
[[nodiscard]] SleepSources sleepSourcesOf(
    AudioSide& audio, const svc::IAnalogStatus& analog) noexcept;

/// The sleep over the listening side. The timer lives in memory: a restart
/// forgets it.
// uses-cert: stamp GOLD 2A3E-6A90-43A5-F974
struct SleepSide {
    /// Builds it; touches nothing. All must outlive it.
    SleepSide(const SleepSources& sources, ListenSide& listening,
              svc::SleepDesk& mailbox) noexcept;

    /// What the sleep route asks, from any task.
    svc::SleepDesk& desk;
    /// Fades and restores the volume.
    svc::SleepOutput output;
    /// Switches off in order when the time is up.
    composition::SleepOff ending;
    /// Counts the time on the services loop.
    svc::SleepRunner runner;
    /// The step of the loop: the runner at its own period.
    boot::ThrottledPeriodic paced;
    /// "sleep" in the "services" section of the health, over the desk.
    svc_shell::SleepHealthPart health;
};

}  // namespace firmware
