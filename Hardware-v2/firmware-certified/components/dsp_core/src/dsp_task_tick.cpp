// uses-cert: stamp-file GOLD 6906-F47A-AD7C-4873
/// @file
/// One period of the DSP task.

#include "dsp/dsp_task_tick.hpp"

#include <cstddef>
#include <variant>

#include "dsp/audio_mailbox_constants.hpp"

namespace dsp {

namespace {

/// Carries out each kind of command on the controls.
// uses-cert: stamp GOLD E3C8-2D64-76B5-23D0
struct CommandRunner {
    /// The controls of the running program.
    AudioControls& controls;
    /// The sound of the running program.
    SoundControls& sound;
    /// The paths of the running program.
    PathControls& paths;

    /// Ramps the volume.
    // uses-cert: stamp GOLD C49F-BD42-6374-6058
    std::expected<void, DspError> operator()(const SetVolumeDb& wanted) const
    {
        return controls.setVolume(wanted.db);
    }

    /// Mutes.
    // uses-cert: stamp GOLD FF70-DDC1-3871-785A
    std::expected<void, DspError> operator()(const Mute& /*wanted*/) const
    {
        return controls.mute();
    }

    /// Unmutes.
    // uses-cert: stamp GOLD F100-B1EB-F032-4524
    std::expected<void, DspError> operator()(const Unmute& /*wanted*/) const
    {
        return controls.unmute();
    }

    /// Routes the source, with no mute of its own.
    // uses-cert: stamp GOLD DBDD-A96C-6C63-2E98
    std::expected<void, DspError> operator()(
        const SetSourceIndex& wanted) const
    {
        return controls.routeTo(wanted.source);
    }

    /// Changes the sound.
    // uses-cert: stamp GOLD B462-D750-C2CB-A31E
    std::expected<void, DspError> operator()(const SoundCommand& wanted) const
    {
        return sound.run(wanted);
    }

    /// Changes a path.
    // uses-cert: stamp GOLD E6EE-0B7E-E188-3F9E
    std::expected<void, DspError> operator()(const PathCommand& wanted) const
    {
        return paths.run(wanted);
    }
};

}  // namespace

// uses-cert: stamp GOLD E9B1-A8FD-5CC0-72C0
void DspTaskTick::tick()
{
    ports_.service.step(ports_.clock.now());
    const DspState state = ports_.service.state();
    if (state != DspState::Running
        || ports_.service.core().seen != CoreSeen::Running) {
        refuseAll(state);
        return;
    }
    if (!audio_ || !enhancements_) {
        readChip();
    }
    for (std::size_t done = 0; done < kCommandsPerTick; ++done) {
        serveOne();
    }
    publish();
}

/// Carries out the oldest command, reads the chip again and answers.
// uses-cert: stamp GOLD 22BD-D819-07C4-3ACD
void DspTaskTick::serveOne()
{
    const auto next = ports_.mailbox.takeNext();
    if (!next) {
        return;
    }
    const auto outcome = std::visit(
        CommandRunner{ports_.controls, ports_.sound, ports_.paths},
        next->command);
    readChip();
    publish();
    ports_.mailbox.complete(next->ticket, outcome);
}

// uses-cert: stamp GOLD D9B5-C3AB-86AF-B3A4
void DspTaskTick::readChip()
{
    audio_ = ports_.controls.settings();
    enhancements_ = ports_.sound.enhancements();
}

/// Forgets the audio and answers what waits or was taken. It does so in one
/// pass, so that a busy producer cannot hold the tick.
// uses-cert: stamp GOLD 2609-1033-CA71-EE88
void DspTaskTick::refuseAll(DspState state)
{
    const bool unpowered = state == DspState::AnalogOff;
    audio_ = std::unexpected(
        unpowered ? DspError::NotPowered : DspError::CoreNotRunning);
    enhancements_ = std::unexpected(audio_.error());
    publish();
    ports_.mailbox.abandonInFlight(
        unpowered ? DspError::NotPowered : DspError::Unhealthy);
}

// uses-cert: stamp GOLD 59EE-0CC0-6A45-D8B1
void DspTaskTick::publish()
{
    // Timed here: a start or a command may have taken long.
    ports_.snapshot.publish({ports_.service.state(),
        ports_.service.lastError(), audio_, ports_.service.core(),
        ports_.clock.now(), enhancements_});
}

}  // namespace dsp
