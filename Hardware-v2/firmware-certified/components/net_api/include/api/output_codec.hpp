// uses-cert: stamp-file GOLD CC1D-0974-AA96-7731
/// @file
/// JSON of /api/audio/output/<id>; the id of the path names the output.
#pragma once

#include <string>
#include <string_view>

#include "api/outputs.hpp"
#include "api/sound_refusals.hpp"
#include "dsp/mixer_types.hpp"

namespace api {

/// Body of GET: power, the stages of that output with their numbers and,
/// for the optical one, the delay.
[[nodiscard]] std::string serializeOutput(const OutputView& view);

/// The change of a PUT: at least one of "power", "correction" (up to the
/// stages of the output; those left out pass through) and, for the optical
/// one, "delay_ms". The refusals are AlwaysOn, TooManyStages,
/// UnstableFilter and OutOfRange; a delay for another output is OutOfRange
/// of ApiError. A refused body asks nothing.
[[nodiscard]] Parsed<OutputChange> parseOutputChange(dsp::MixerOutput output,
                                                     std::string_view body);

}  // namespace api
