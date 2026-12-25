// uses-cert: stamp-file GOLD 20F6-51B9-57BF-7AC4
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
// uses-cert: stamp GOLD 989F-65B1-DA84-EFD5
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

    /// Routes the source, with no mute of its own.
    // uses-cert: stamp GOLD 4808-66F0-F7A6-EB1B
    std::expected<void, DspError> operator()(
        const SetSourceIndex& wanted) const
    {
        return controls.routeTo(wanted.source);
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

    /// Makes an input sound its own way, one owner after the other.
    // uses-cert: stamp GOLD CDA4-2141-DD7C-8CB9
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

// uses-cert: stamp GOLD 8CA1-1D85-B604-20B0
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
// uses-cert: stamp GOLD F77C-5BC5-9E56-F49F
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
    }
    for (std::size_t done = 0; done < kCommandsPerTick; ++done) {
        serveOne();
    }
    meters_.step();
    publish();
}

/// Carries out the oldest command, reads the chip again and answers.
// uses-cert: stamp GOLD 35BA-2920-ECFE-531C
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

// uses-cert: stamp GOLD 3BA8-F385-8AE8-24CA
void DspTaskTick::readChip()
{
    audio_ = ports_.controls.settings();
    enhancements_ = ports_.sounds.sound.enhancements();
}

/// Forgets the audio and answers what waits or was taken. It does so in one
/// pass, so that a busy producer cannot hold the tick.
// uses-cert: stamp GOLD 8EB6-DEB3-5E4C-BBD7
void DspTaskTick::refuseAll(DspState state)
{
    const DspError refusal = refusalIn(state);
    ports_.sounds.features.invalidate();
    meters_.forget();
    // The status of a core that stopped keeps saying so.
    audio_ = std::unexpected(refusal == DspError::Unhealthy
            ? DspError::CoreNotRunning
            : refusal);
    enhancements_ = std::unexpected(audio_.error());
    publish();
    ports_.mailbox.abandonInFlight(refusal);
}

/// The cells of a foreign program are unknown: nothing is read or written.
// uses-cert: stamp GOLD A641-3A28-E65C-109E
void DspTaskTick::refuseForeign()
{
    audio_ = std::unexpected(DspError::ForeignProgram);
    enhancements_ = std::unexpected(audio_.error());
    meters_.forget();
    publish();
    ports_.mailbox.abandonInFlight(DspError::ForeignProgram);
}

// uses-cert: stamp GOLD EE10-C551-FABE-0ED9
void DspTaskTick::publish()
{
    // Timed here: a start or a command may have taken long.
    ports_.snapshot.publish({ports_.service.state(),
        ports_.service.lastError(), audio_, ports_.service.core(),
        ports_.clock.now(), enhancements_,
        ports_.sounds.features.desired()});
    ports_.snapshot.publishMeters(meters_.latest());
}

/// Holds the sound while the chip is being loaded or is lent.
// uses-cert: stamp GOLD 4E44-5973-0940-EC94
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
// uses-cert: stamp GOLD 8294-B66B-86F0-6C9A
void DspTaskTick::followUpdate()
{
    if (ports_.sharers.update.inProgress()) {
        ports_.sharers.hold.hold(HoldReason::Ota);
    } else {
        ports_.sharers.hold.release(HoldReason::Ota);
    }
}

/// The gate: every command reaches the chip through here. The current volume
/// is what the chip was last read to hold, not what was last asked.
// uses-cert: stamp GOLD EC3F-E79B-B966-1F18
std::optional<DspError> DspTaskTick::heldRefusal(const AudioCommand& command)
{
    // Asked again: an update may have begun since the tick started.
    followUpdate();
    const auto reason = ports_.sharers.hold.reason();
    const std::optional<double> current =
        audio_ ? std::optional{audio_->volumeDb} : std::nullopt;
    if (!reason || !opensSound(command, current)) {
        return std::nullopt;
    }
    return heldError(*reason);
}

}  // namespace dsp
