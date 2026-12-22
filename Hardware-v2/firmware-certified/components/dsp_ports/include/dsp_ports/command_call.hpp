// uses-cert: stamp-file GOLD 5927-B066-6DCF-B23F
/// @file
/// One command for the DSP task, from submit to answer.
#pragma once

#include <chrono>
#include <expected>

#include "dsp/audio_command.hpp"
#include "dsp/audio_mailbox.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"

namespace dsp_ports {

/// Submits the command and waits for its answer, at most for the timeout.
/// It blocks, so it must not be called from the DSP task. The errors are
/// those of submit and awaitResult.
[[nodiscard]] std::expected<void, dsp::DspError> carryOut(
    dsp::AudioMailbox& mailbox, dsp::AudioCommand command,
    std::chrono::milliseconds timeout = kCommandTimeout);

}  // namespace dsp_ports
