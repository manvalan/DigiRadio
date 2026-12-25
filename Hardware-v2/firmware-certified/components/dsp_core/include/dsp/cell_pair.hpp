// uses-cert: stamp-file GOLD CF4F-6543-0974-96F7
/// @file
/// One word for the two cells of a stereo parameter.
#pragma once

#include <expected>

#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/param_word.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_modes.hpp"

namespace dsp::mixer {

/// Writes the word into both cells: in one safeload where the cells are
/// neighbours, left then right otherwise.
[[nodiscard]] std::expected<void, DspError> writePair(
    SafeloadWriter& writer, const StereoCells& cells, ParamWord word);

/// Writes a strip mute. After a mute that closes it waits for the hardware
/// slew, so that what follows under it is not heard.
[[nodiscard]] std::expected<void, DspError> writeMute(SafeloadWriter& writer,
    IDspDelay& delay, const StereoCells& cells, MuteState state);

}  // namespace dsp::mixer
