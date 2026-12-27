// uses-cert: stamp-file GOLD 24FC-DB0B-270B-5666
/// @file
/// One period of the DSP task.

#include "dsp/dsp_task_tick.hpp"

#include <cstddef>
#include <variant>

#include "dsp/audio_mailbox_constants.hpp"
#include "dsp/sound_gate.hpp"

namespace dsp {

namespace {

/// Carries out each kind of command on the controls.
// uses-cert: stamp GOLD 8552-34B3-2CF6-5026
struct CommandRunner {
    /// The controls of the running program.
    AudioControls& controls;
    /// The sound of the running program.
    SoundPorts sounds;

    /// Ramps the volume.
    // uses-cert: stamp GOLD 62A0-A056-B07C-2F6C
    std::expected<void, DspError> operator()(const SetVolumeDb& wanted) const
    {
        return controls.setVolume(wanted.db);
    }

    /// Mutes.
    // uses-cert: stamp GOLD 8172-BC78-29C3-9C66
    std::expected<void, DspError> operator()(const Mute& /*wanted*/) const
    {
        return controls.mute();
    }

    /// Unmutes.
    // uses-cert: stamp GOLD 7AAF-A8DC-84B2-AF62
    std::expected<void, DspError> operator()(const Unmute& /*wanted*/) const
    {
        return controls.unmute();
    }

    /// Crosses to the source, with no mute of its own.
    // uses-cert: stamp GOLD 2A96-936E-07A1-D3A2
    std::expected<void, DspError> operator()(
        const SetSourceIndex& wanted) const
    {
        return sounds.scenes.listen(wanted.source);
    }

    /// Changes the sound.
    // uses-cert: stamp GOLD 2974-AA12-2917-F397
    std::expected<void, DspError> operator()(const SoundCommand& wanted) const
    {
        return sounds.sound.run(wanted);
    }

    /// Changes a path.
    // uses-cert: stamp GOLD EE5C-62D6-3A95-F9A9
    std::expected<void, DspError> operator()(const PathCommand& wanted) const
    {
        return sounds.paths.run(wanted);
    }

    /// Changes a group of the wanted sound.
    // uses-cert: stamp GOLD 918F-E068-1227-E3BA
    std::expected<void, DspError> operator()(const ChangeFeature& wanted) const
    {
        return sounds.features.change(wanted.change);
    }

    /// Changes the mixer, the equalizer or an output.
    // uses-cert: stamp GOLD 0BC5-6882-8572-36A2
    std::expected<void, DspError> operator()(
        const mixer::MixCommand& wanted) const
    {
        return sounds.scenes.run(wanted);
    }

    /// Makes an input sound its own way, one owner after the other.
    // uses-cert: stamp GOLD BBB4-2891-CCBB-640B
    std::expected<void, DspError> operator()(
        const ApplySourceSound& wanted) const
    {
        return sounds.features.change(wanted.eq)
            .and_then([this, &wanted] {
                return sounds.paths.run(wanted.trim);
            })
            .and_then([this, &wanted] {
                return sounds.sound.run(wanted.loudness);
            });
    }
};

/// What a command is told in a state that cannot serve it.
// uses-cert: stamp GOLD 5AD9-063D-BF5B-4FC7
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

// uses-cert: stamp GOLD FCD8-D378-A88C-80C1
void DspTaskTick::tick()
{
    ports_.service.step(ports_.clock.now());
    ports_.sharers.job.step(ports_.clock.now());
    const DspState state = ports_.service.state();
    followChip(state);
    if (state != DspState::Running
        || ports_.service.core().seen != CoreSeen::Running) {
        refuseAll(state);
        return;
    }
    if (ports_.sharers.origin.origin() == ProgramOrigin::Foreign) {
        refuseForeign();
        return;
    }
    serveRunning();
}

/// The work of a tick on a running program of the firmware.
// uses-cert: stamp GOLD 5D23-6055-22E5-28AC
void DspTaskTick::serveRunning()
{
    if (!audio_ || !enhancements_) {
        readChip();
        // Just started, or unreadable: the meters wait.
        meters_.hold();
    }
    // A failure leaves the stages marked: the next tick tries again. While
    // the sound is held the wanted bands wait, as any other opening does.
    if (!ports_.sharers.hold.reason()) {
        static_cast<void>(ports_.sounds.features.reapply());
        static_cast<void>(ports_.sounds.paths.reapply());
        ports_.sounds.scenes.retryOptical();
    }
    for (std::size_t done = 0; done < kCommandsPerTick; ++done) {
        serveOne();
    }
    meters_.step();
    publish();
}

/// Carries out the oldest command, reads the chip again and answers.
// uses-cert: stamp GOLD 5E5E-A6A5-65BE-CC6D
void DspTaskTick::serveOne()
{
    auto next = ports_.mailbox.takeNext();
    if (!next) {
        return;
    }
    const Gated gate = gated(std::move(next->command));
    if (!gate.run) {
        ports_.mailbox.complete(
            next->ticket, std::unexpected(*gate.refusal));
        return;
    }
    auto outcome = std::visit(
        CommandRunner{ports_.controls, ports_.sounds}, *gate.run);
    meters_.hold();
    readChip();
    publish();
    // A refusal is told also when what closes was carried out.
    if (outcome && gate.refusal) {
        outcome = std::unexpected(*gate.refusal);
    }
    ports_.mailbox.complete(next->ticket, outcome);
}

// uses-cert: stamp GOLD 8CC2-74A2-ABBF-3927
void DspTaskTick::readChip()
{
    audio_ = ports_.controls.settings();
    enhancements_ = ports_.sounds.sound.enhancements();
    const auto held = ports_.sounds.paths.mixerChipState();
    mixer_ = held ? std::optional{*held} : std::nullopt;
}

/// Forgets the audio and answers what waits or was taken. It does so in one
/// pass, so that a busy producer cannot hold the tick.
// uses-cert: stamp GOLD A958-895B-D374-A888
void DspTaskTick::refuseAll(DspState state)
{
    const DspError refusal = refusalIn(state);
    ports_.sounds.features.invalidate();
    ports_.sounds.paths.forget();
    if (state == DspState::AnalogOff) {
        ports_.sounds.scenes.outputsClosed();
    }
    meters_.forget();
    // The status of a core that stopped keeps saying so.
    audio_ = std::unexpected(refusal == DspError::Unhealthy
            ? DspError::CoreNotRunning
            : refusal);
    enhancements_ = std::unexpected(audio_.error());
    mixer_.reset();
    publish();
    ports_.mailbox.abandonInFlight(refusal);
}

/// The cells of a foreign program are unknown: nothing is read or written.
// uses-cert: stamp GOLD 16EA-6702-02B2-53A4
void DspTaskTick::refuseForeign()
{
    audio_ = std::unexpected(DspError::ForeignProgram);
    enhancements_ = std::unexpected(audio_.error());
    mixer_.reset();
    meters_.forget();
    publish();
    ports_.mailbox.abandonInFlight(DspError::ForeignProgram);
}

// uses-cert: stamp GOLD AE73-2D9F-F892-E448
void DspTaskTick::publish()
{
    // Timed here: a start or a command may have taken long.
    ports_.snapshot.publish({ports_.service.state(),
        ports_.service.lastError(), audio_, ports_.service.core(),
        ports_.clock.now(), enhancements_,
        ports_.sounds.features.desired()});
    ports_.snapshot.publishMeters(meters_.latest());
    ports_.snapshot.publishMixer(mixer_);
    const PlayingSound playing = ports_.sounds.scenes.playing();
    ports_.snapshot.publishSound(playing);
    publishOptical(playing);
}

/// What the optical output is known to be, a refusal to switch it on first.
// uses-cert: stamp GOLD 5474-C63F-A62D-BD62
void DspTaskTick::publishOptical(const PlayingSound& playing)
{
    const mixer::ToslinkPower* optical = ports_.sounds.optical;
    std::optional<mixer::OpticalState> known =
        optical != nullptr ? std::optional{optical->state()} : std::nullopt;
    if (playing.optical.refused) {
        known = mixer::OpticalState::Refused;
    }
    ports_.snapshot.publishOptical(known);
}

/// Holds the sound while the chip is being loaded or is lent.
// uses-cert: stamp GOLD 7941-4972-791C-9274
void DspTaskTick::followChip(DspState state)
{
    const bool away = state == DspState::Booting
        || state == DspState::Loading || state == DspState::Maintenance;
    if (away) {
        ports_.sharers.hold.hold(HoldReason::DspDownload);
    } else {
        ports_.sharers.hold.release(HoldReason::DspDownload);
    }
    followUpdate();
}

/// Holds the sound while an image is being received.
// uses-cert: stamp GOLD 999F-3C12-AAC6-0F0B
void DspTaskTick::followUpdate()
{
    if (ports_.sharers.update.inProgress()) {
        ports_.sharers.hold.hold(HoldReason::Ota);
    } else {
        ports_.sharers.hold.release(HoldReason::Ota);
    }
}

/// The gate: every command reaches the chip through here. The levels it is
/// judged against are those of the running program: the volume as last read
/// from the chip, not as last asked, with the trims and the strips. They are
/// forgotten whenever the program is not running (refuseAll, refuseForeign),
/// so after a download or a power cycle they are unknown until read again.
// uses-cert: stamp GOLD D48D-D08E-5C93-15C4
DspTaskTick::Gated DspTaskTick::gated(AudioCommand command)
{
    // Asked again: an update may have begun since the tick started.
    followUpdate();
    const auto reason = ports_.sharers.hold.reason();
    HeldLevels held{
        audio_ ? std::optional{ChipVolume{audio_->volumeDb}} : std::nullopt,
        mixer_, std::nullopt};
    if (mixer_) {
        held.playing = ports_.sounds.scenes.playing().scene;
    }
    if (!reason || !opensSound(command, held)) {
        return {std::move(command), std::nullopt};
    }
    return {closingPartOf(command, held), heldError(*reason)};
}

}  // namespace dsp
