// uses-cert: stamp-file GOLD 67FF-EEE2-DE48-D56B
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

// uses-cert: stamp GOLD 2B93-1AF9-73ED-4973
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
// uses-cert: stamp GOLD AFB4-BE42-8490-D017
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
// uses-cert: stamp GOLD B5F8-E86B-2ADB-F911
void DspTaskTick::serveOne()
{
    const auto next = ports_.mailbox.takeNext();
    if (!next) {
        return;
    }
    if (const auto refusal = heldRefusal(next->command)) {
        ports_.mailbox.complete(next->ticket, std::unexpected(*refusal));
        return;
    }
    const auto outcome = std::visit(
        CommandRunner{ports_.controls, ports_.sounds}, next->command);
    meters_.hold();
    readChip();
    publish();
    ports_.mailbox.complete(next->ticket, outcome);
}

// uses-cert: stamp GOLD 0AD3-E9E4-EFF8-91B6
void DspTaskTick::readChip()
{
    audio_ = ports_.controls.settings();
    enhancements_ = ports_.sounds.sound.enhancements();
    const auto held = ports_.sounds.paths.mixerChipState();
    mixer_ = held ? std::optional{*held} : std::nullopt;
}

/// Forgets the audio and answers what waits or was taken. It does so in one
/// pass, so that a busy producer cannot hold the tick.
// uses-cert: stamp GOLD F0DA-49BB-9103-3661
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
// uses-cert: stamp GOLD C3C8-2C88-7DBC-48CE
void DspTaskTick::refuseForeign()
{
    audio_ = std::unexpected(DspError::ForeignProgram);
    enhancements_ = std::unexpected(audio_.error());
    mixer_.reset();
    meters_.forget();
    publish();
    ports_.mailbox.abandonInFlight(DspError::ForeignProgram);
}

// uses-cert: stamp GOLD 6BCF-4202-6A7A-DE1B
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
// uses-cert: stamp GOLD 0B41-6F4B-8F49-4180
void DspTaskTick::publishOptical(const PlayingSound& playing)
{
    const mixer::ToslinkPower* optical = ports_.sounds.optical;
    std::optional<mixer::OpticalState> known =
        optical != nullptr ? std::optional{optical->state()} : std::nullopt;
    if (playing.opticalRefused) {
        known = mixer::OpticalState::Refused;
    }
    ports_.snapshot.publishOptical(known);
}

/// Holds the sound while the chip is being loaded or is lent.
// uses-cert: stamp GOLD F7FB-0D01-ADBA-5FA9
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
// uses-cert: stamp GOLD E7AD-6DC7-010A-C163
void DspTaskTick::followUpdate()
{
    if (ports_.sharers.update.inProgress()) {
        ports_.sharers.hold.hold(HoldReason::Ota);
    } else {
        ports_.sharers.hold.release(HoldReason::Ota);
    }
}

/// The gate: every command reaches the chip through here. The current volume
/// and trims are what the chip was last read to hold, not what was last
/// asked.
// uses-cert: stamp GOLD 5776-B553-205D-F0BC
std::optional<DspError> DspTaskTick::heldRefusal(const AudioCommand& command)
{
    // Asked again: an update may have begun since the tick started.
    followUpdate();
    const auto reason = ports_.sharers.hold.reason();
    const std::optional<double> current =
        audio_ ? std::optional{audio_->volumeDb} : std::nullopt;
    const mixer::MixScene playing = ports_.sounds.scenes.playing().scene;
    if (!reason || !opensSound(
            command, current, mixer_ ? &*mixer_ : nullptr, &playing)) {
        return std::nullopt;
    }
    return heldError(*reason);
}

}  // namespace dsp
