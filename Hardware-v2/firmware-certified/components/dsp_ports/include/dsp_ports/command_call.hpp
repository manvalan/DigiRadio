// uses-cert: stamp-file GOLD 75DE-3B60-9C7B-A4C4
/// @file
/// One command for the DSP task, from submit to answer.
#pragma once

#include <chrono>
#include <expected>
#include <functional>

#include "dsp/audio_command.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp_ports {

/// Submits the command and waits that long for its answer. It blocks, so it
/// must not be called from the DSP task. The errors are those of submit and
/// awaitResult.
[[nodiscard]] std::expected<void, dsp::DspError> carryOut(
    dsp::AudioMailbox& mailbox, dsp::AudioCommand command,
    std::chrono::milliseconds timeout);

/// The wait of a command the mixer or the mute of the services sends, so
/// that one command is never given two waits: kSwitchCommandTimeout for the
/// mute of the source, kVolumeTimeout for the volume and
/// kSoundCommandTimeout for the other commands of the mixer.
[[nodiscard]] std::chrono::milliseconds mixerCommandWait(
    const dsp::AudioCommand& command);

/// How a command that answers late is known to have taken effect.
// uses-cert: stamp GOLD 4697-6963-1E11-FB3B
struct Confirmation {
    /// Whether the state the DSP task published last is the wanted one.
    std::function<bool()> inForce;
    /// Longest second wait for it to be; with zero the state is not looked
    /// at.
    std::chrono::milliseconds patience;
};

/// As carryOut, but a command the task had taken when the wait expired
/// succeeds if its wanted state comes into force within the patience, and is
/// OutcomeUnknown otherwise. A command still queued then is withdrawn and is
/// Timeout: the state is not looked at. A state already wanted before the
/// command cannot be told from its effect.
[[nodiscard]] std::expected<void, dsp::DspError> carryOutAndConfirm(
    dsp::AudioMailbox& mailbox, dsp::AudioCommand command,
    std::chrono::milliseconds timeout, const Confirmation& confirmation);

}  // namespace dsp_ports
