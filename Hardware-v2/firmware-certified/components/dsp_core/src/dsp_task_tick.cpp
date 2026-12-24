// uses-cert: stamp-file GOLD 2F1D-DD5F-DB89-746A
/// @file
/// One period of the DSP task.

#include "dsp/dsp_task_tick.hpp"

#include <cstddef>
#include <variant>

#include "dsp/audio_mailbox_constants.hpp"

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

// uses-cert: stamp GOLD 50DD-A250-2667-D279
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
    serveRunning();
}

/// The work of a tick on a running program of the firmware.
// uses-cert: stamp GOLD A915-F055-FC8C-C024
void DspTaskTick::serveRunning()
{
    if (!audio_ || !enhancements_) {
        readChip();
        // Just started, or unreadable: the meters wait.
        meters_.hold();
    }
    // A failure leaves the stages marked: the next tick tries again.
    static_cast<void>(ports_.sounds.features.reapply());
    for (std::size_t done = 0; done < kCommandsPerTick; ++done) {
        serveOne();
    }
    meters_.step();
    publish();
}

/// Carries out the oldest command, reads the chip again and answers.
// uses-cert: stamp GOLD 0ADF-C027-054F-E4A2
void DspTaskTick::serveOne()
{
    const auto next = ports_.mailbox.takeNext();
    if (!next) {
        return;
    }
    const auto outcome = std::visit(
        CommandRunner{ports_.controls, ports_.sounds}, next->command);
    meters_.hold();
    readChip();
    publish();
    ports_.mailbox.complete(next->ticket, outcome);
}

// uses-cert: stamp GOLD 5DC6-7404-0CB9-CC84
void DspTaskTick::readChip()
{
    audio_ = ports_.controls.settings();
    enhancements_ = ports_.sounds.sound.enhancements();
}

/// Forgets the audio and answers what waits or was taken. It does so in one
/// pass, so that a busy producer cannot hold the tick.
// uses-cert: stamp GOLD 6562-0D12-429F-9E0B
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
// uses-cert: stamp GOLD 9214-9C2D-AFD8-C6B7
void DspTaskTick::refuseForeign()
{
    audio_ = std::unexpected(DspError::ForeignProgram);
    enhancements_ = std::unexpected(audio_.error());
    meters_.forget();
    publish();
    ports_.mailbox.abandonInFlight(DspError::ForeignProgram);
}

// uses-cert: stamp GOLD 5507-04A4-51BC-8750
void DspTaskTick::publish()
{
    // Timed here: a start or a command may have taken long.
    ports_.snapshot.publish({ports_.service.state(),
        ports_.service.lastError(), audio_, ports_.service.core(),
        ports_.clock.now(), enhancements_,
        ports_.sounds.features.desired()});
    ports_.snapshot.publishMeters(meters_.latest());
}

}  // namespace dsp
