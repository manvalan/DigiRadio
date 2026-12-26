// uses-cert: stamp-file GOLD 9A70-699A-6135-AAFF
/// @file
/// How the ports of the v6 sound reach the desk of the DSP task.
#pragma once

#include <chrono>
#include <expected>

#include "api/sound_refusals.hpp"
#include "dsp/audio_command.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/playing_sound.hpp"

namespace dsp_ports {

/// The mailbox and what the task publishes. Both must outlive the link.
// uses-cert: stamp GOLD 845F-1BA3-1871-FFBE
struct DeskLink {
    dsp::AudioMailbox& mailbox;
    const dsp::AudioSnapshot& snapshot;
};

using Answer = std::expected<void, api::SoundRefusal>;

/// AnalogOff without the supply, Busy on a chip that is not running.
[[nodiscard]] Answer readyOf(const DeskLink& link);

/// What plays; the factory sound before the task published any.
[[nodiscard]] dsp::PlayingSound playingOf(const DeskLink& link);

/// One command to the task, with its own time budget.
[[nodiscard]] Answer sendToDesk(const DeskLink& link,
    dsp::AudioCommand command, std::chrono::milliseconds timeout);

/// What the app is told about a command that failed.
[[nodiscard]] api::SoundRefusal soundRefusalFor(dsp::DspError cause);

}  // namespace dsp_ports
