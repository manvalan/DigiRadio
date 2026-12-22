// uses-cert: stamp-file GOLD 7AA2-B3E9-3BD2-B4F1
/// @file
/// One period of the DSP task.

#include "dsp/dsp_task_tick.hpp"

#include <cstddef>
#include <variant>

#include "dsp/audio_mailbox_constants.hpp"
#include "dsp/muted_maintenance.hpp"

namespace dsp {

// A reload leaves the chip reset: no further command in the same tick.
static_assert(kCommandsPerTick == 1);

namespace {

/// Carries out each kind of command on the controls.
// uses-cert: stamp GOLD 98CE-2730-DE74-4FD7
struct CommandRunner {
    /// The controls of the running program.
    AudioControls& controls;
    /// The sound of the running program.
    SoundPorts sounds;
    /// Lends the chip and takes it back.
    DspService& service;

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
    // uses-cert: stamp GOLD AD67-8009-39AF-6240
    std::expected<void, DspError> operator()(const SoundCommand& wanted) const
    {
        return sounds.sound.run(wanted);
    }

    /// Changes a path.
    // uses-cert: stamp GOLD 9AA0-3DB0-BB00-6304
    std::expected<void, DspError> operator()(const PathCommand& wanted) const
    {
        return sounds.paths.run(wanted);
    }

    /// Changes a group of the wanted sound.
    // uses-cert: stamp GOLD 09A6-4B40-393A-3628
    std::expected<void, DspError> operator()(const ChangeFeature& wanted) const
    {
        return sounds.features.change(wanted.change);
    }

    /// Has the next tick download the program again, without a pop.
    // uses-cert: stamp GOLD AF55-3499-5596-ECE0
    std::expected<void, DspError> operator()(
        const ReloadProgram& /*wanted*/) const
    {
        MutedMaintenance lender{service, controls};
        return lender.beginMaintenance().transform(
            [&lender] { lender.endMaintenance(); });
    }

    /// Makes an input sound its own way, one owner after the other.
    // uses-cert: stamp GOLD 00AE-5A4F-4B31-C5AA
    std::expected<void, DspError> operator()(
        const ApplySourceSound& wanted) const
    {
        return sounds.features.change(wanted.eq)
            .and_then([this, &wanted] {
                return sounds.paths.run(wanted.trim);
            })
            .and_then([this, &wanted] {
                return sounds.sound.run(wanted.loudness);
            })
            .and_then([this, &wanted] {
                return sounds.sound.run(wanted.bass);
            });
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

// uses-cert: stamp GOLD C0FE-4BE5-AC17-025C
void DspTaskTick::tick()
{
    ports_.service.step(ports_.clock.now());
    ports_.sharers.job.step(ports_.clock.now());
    const DspState state = ports_.service.state();
    if (state != DspState::Running
        || ports_.service.core().seen != CoreSeen::Running) {
        refuseAll(state);
        return;
    }
    if (ports_.sharers.origin.origin() == ProgramOrigin::Foreign) {
        refuseForeign();
        return;
    }
    if (!audio_ || !enhancements_) {
        readChip();
    }
    // A failure leaves the stages marked: the next tick tries again.
    static_cast<void>(ports_.sounds.features.reapply());
    for (std::size_t done = 0; done < kCommandsPerTick; ++done) {
        serveOne();
    }
    publish();
}

/// Carries out the oldest command, reads the chip again and answers.
// uses-cert: stamp GOLD 7B8F-DA0F-E29B-9519
void DspTaskTick::serveOne()
{
    const auto next = ports_.mailbox.takeNext();
    if (!next) {
        return;
    }
    const auto outcome = std::visit(
        CommandRunner{ports_.controls, ports_.sounds, ports_.service},
        next->command);
    noteChip();
    publish();
    ports_.mailbox.complete(next->ticket, outcome);
}

/// After a command: reads the chip, or forgets it when it was reloaded.
// uses-cert: stamp GOLD BE4B-7642-C9C9-2675
void DspTaskTick::noteChip()
{
    if (ports_.service.state() == DspState::Running) {
        readChip();
        return;
    }
    audio_ = std::unexpected(DspError::Busy);
    enhancements_ = std::unexpected(DspError::Busy);
    ports_.sounds.paths.forget();
}

// uses-cert: stamp GOLD 4342-6C37-E80B-345F
void DspTaskTick::readChip()
{
    audio_ = ports_.controls.settings();
    enhancements_ = ports_.sounds.sound.enhancements();
}

/// Forgets the audio and answers what waits or was taken. It does so in one
/// pass, so that a busy producer cannot hold the tick.
// uses-cert: stamp GOLD 8D19-B66A-3148-5E1E
void DspTaskTick::refuseAll(DspState state)
{
    const DspError refusal = refusalIn(state);
    ports_.sounds.features.invalidate();
    ports_.sounds.paths.forget();
    // The status of a core that stopped keeps saying so.
    audio_ = std::unexpected(refusal == DspError::Unhealthy
            ? DspError::CoreNotRunning
            : refusal);
    enhancements_ = std::unexpected(audio_.error());
    publish();
    ports_.mailbox.abandonInFlight(refusal);
}

/// The cells of a foreign program are unknown: nothing is read or written.
// uses-cert: stamp GOLD 9F11-157F-92A0-097F
void DspTaskTick::refuseForeign()
{
    audio_ = std::unexpected(DspError::ForeignProgram);
    enhancements_ = std::unexpected(audio_.error());
    publish();
    ports_.mailbox.abandonInFlight(DspError::ForeignProgram);
}

// uses-cert: stamp GOLD 3F89-04B8-05F8-9A5C
void DspTaskTick::publish()
{
    ports_.snapshot.publishPaths(ports_.sounds.paths.state());
    // Timed here: a start or a command may have taken long.
    ports_.snapshot.publish({ports_.service.state(),
        ports_.service.lastError(), audio_, ports_.service.core(),
        ports_.clock.now(), enhancements_,
        ports_.sounds.features.desired()});
}

}  // namespace dsp
