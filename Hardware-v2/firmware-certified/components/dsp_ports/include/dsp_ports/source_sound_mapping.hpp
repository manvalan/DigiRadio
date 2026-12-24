// uses-cert: stamp-file GOLD 15C8-86D2-0651-8BB0
/// @file
/// Translation of a sound profile into the command of the DSP task.
#pragma once

#include <expected>

#include "core/sound_profile.hpp"
#include "dsp/audio_command.hpp"
#include "dsp/dsp_error.hpp"
#include "svc/profiled_source.hpp"
#include "svc/sound_profile_sink.hpp"

namespace dsp_ports {

/// Rejected when the stage, taken as the locked one, holds a band: the
/// high pass is always the program's.
[[nodiscard]] std::expected<void, svc::SinkError> checkLocked(
    const core::EqStage& stage);

/// The trim of an input: its calibration plus the level of the source,
/// held within the range of the trim.
[[nodiscard]] std::expected<dsp::TrimGain, svc::SinkError> trimOf(
    core::TrimGain level, core::Level<core::ddB> calibration);

/// The command that makes the input of the source sound as the profile.
/// Fm and Dab share the radio input. Rejected for a profile the DSP cannot
/// hold.
[[nodiscard]] std::expected<dsp::ApplySourceSound, svc::SinkError>
sourceSoundOf(svc::ProfiledSource source, const core::SoundProfile& profile);

/// The failure of the sink for a cause of the DSP.
[[nodiscard]] svc::SinkError sinkErrorOf(dsp::DspError cause);

}  // namespace dsp_ports
