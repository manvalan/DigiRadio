// uses-cert: stamp-file GOLD 3559-33CF-2DE3-1D63
/// @file
/// The one place where an input of the mixer becomes the input of a trim or
/// of the source selector.
#pragma once

#include <optional>

#include "dsp/audio_settings.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp {

/// The trimmed input of the strip.
[[nodiscard]] TrimInput trimInputOf(MixerInput input);

/// The selector position of the strip.
[[nodiscard]] SourceIndex sourceIndexOf(MixerInput input);

/// The strip of the selector position; the beep has none.
[[nodiscard]] std::optional<MixerInput> mixerInputOf(SourceIndex source);

}  // namespace dsp
