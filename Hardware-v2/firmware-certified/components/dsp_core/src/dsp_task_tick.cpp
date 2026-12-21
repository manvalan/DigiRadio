// uses-cert: stamp-file GOLD DC16-E4E0-9E9B-8903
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

}  // namespace

// uses-cert: stamp GOLD 1F05-8DD5-563C-6A8C
void DspTaskTick::tick()
{
    ports_.service.step();
    const DspState state = ports_.service.state();
    if (state != DspState::Running) {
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
// uses-cert: stamp GOLD BB4E-0D10-F869-56F5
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
// uses-cert: stamp GOLD 1DD7-005D-FEB2-3073
void DspTaskTick::refuseAll(DspState state)
{
    const bool unpowered = state == DspState::AnalogOff;
    audio_ = std::unexpected(
        unpowered ? DspError::NotPowered : DspError::CoreNotRunning);
    publish();
    ports_.mailbox.abandonInFlight(
        unpowered ? DspError::NotPowered : DspError::Unhealthy);
}

// uses-cert: stamp GOLD 3418-59AF-7D3D-320D
void DspTaskTick::publish()
{
    ports_.snapshot.publish(
        {ports_.service.state(), ports_.service.lastError(), audio_});
}

}  // namespace dsp
