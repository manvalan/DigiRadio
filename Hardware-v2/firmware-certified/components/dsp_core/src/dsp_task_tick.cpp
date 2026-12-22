// uses-cert: stamp-file GOLD A5FF-B77B-FBD8-E64F
/// @file
/// One period of the DSP task.

#include "dsp/dsp_task_tick.hpp"

#include <cstddef>
#include <variant>

#include "dsp/audio_mailbox_constants.hpp"

namespace dsp {

namespace {

/// Carries out each kind of command on the controls.
// uses-cert: stamp GOLD 2ADA-63FF-01CE-AC12
struct CommandRunner {
    /// The controls of the running program.
    AudioControls& controls;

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
};

/// What a command is told in a state that cannot serve it.
// uses-cert: stamp GOLD C108-E784-A161-F332
DspError refusalIn(DspState state)
{
    if (state == DspState::AnalogOff) {
        return DspError::NotPowered;
    }
    const bool lent =
        state == DspState::Maintenance || state == DspState::Booting;
    return lent ? DspError::Busy : DspError::Unhealthy;
}

}  // namespace

// uses-cert: stamp GOLD 655B-96EE-7CEE-EB00
void DspTaskTick::tick()
{
    ports_.service.step(ports_.clock.now());
    ports_.job.step(ports_.clock.now());
    const DspState state = ports_.service.state();
    if (state != DspState::Running
        || ports_.service.core().seen != CoreSeen::Running) {
        refuseAll(state);
        return;
    }
    if (!audio_) {
        audio_ = ports_.controls.settings();
    }
    for (std::size_t done = 0; done < kCommandsPerTick; ++done) {
        serveOne();
    }
    publish();
}

/// Carries out the oldest command, reads the chip again and answers.
// uses-cert: stamp GOLD 7AF0-8161-F65B-D5E5
void DspTaskTick::serveOne()
{
    const auto next = ports_.mailbox.takeNext();
    if (!next) {
        return;
    }
    const auto outcome =
        std::visit(CommandRunner{ports_.controls}, next->command);
    audio_ = ports_.controls.settings();
    publish();
    ports_.mailbox.complete(next->ticket, outcome);
}

/// Forgets the audio and answers what waits or was taken. It does so in one
/// pass, so that a busy producer cannot hold the tick.
// uses-cert: stamp GOLD 7C90-57A1-3CF3-BBDB
void DspTaskTick::refuseAll(DspState state)
{
    const DspError refusal = refusalIn(state);
    // The status of a core that stopped keeps saying so.
    audio_ = std::unexpected(refusal == DspError::Unhealthy
            ? DspError::CoreNotRunning
            : refusal);
    publish();
    ports_.mailbox.abandonInFlight(refusal);
}

// uses-cert: stamp GOLD 5EBC-EBC6-6B38-9C20
void DspTaskTick::publish()
{
    // Timed here: a start or a command may have taken long.
    ports_.snapshot.publish({ports_.service.state(),
        ports_.service.lastError(), audio_, ports_.service.core(),
        ports_.clock.now()});
}

}  // namespace dsp
