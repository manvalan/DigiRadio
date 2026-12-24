// uses-cert: stamp-file GOLD E21A-CF26-B158-D976
/// @file
/// The names of the mixer in the JSON of the app.
#pragma once

#include <string_view>

#include "dsp/mixer_types.hpp"

namespace dsp {

/// Why a change was refused.
[[nodiscard]] std::string_view nameOf(MixerRefusal refusal);

/// The input.
[[nodiscard]] std::string_view nameOf(MixerInput input);

/// The output.
[[nodiscard]] std::string_view nameOf(MixerOutput output);

/// Whether a level moves.
[[nodiscard]] std::string_view nameOf(LevelKind kind);

/// How a strip is muted.
[[nodiscard]] std::string_view nameOf(MuteKind kind);

}  // namespace dsp
