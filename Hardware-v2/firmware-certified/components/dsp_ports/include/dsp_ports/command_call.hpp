// uses-cert: stamp-file GOLD C6D7-C2FE-D7AE-F536
/// @file
/// One command for the DSP task, from submit to answer.
#pragma once

#include <expected>

#include "dsp/audio_command.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/dsp_error.hpp"

namespace dsp_ports {

/// Submits the command and waits kCommandTimeout for its answer. It blocks,
/// so it must not be called from the DSP task. The errors are those of
/// submit and awaitResult.
[[nodiscard]] std::expected<void, dsp::DspError> carryOut(
    dsp::AudioMailbox& mailbox, dsp::AudioCommand command);

}  // namespace dsp_ports
