// uses-cert: stamp-file GOLD 85D3-00D9-DC24-1839
/// @file
/// What the strips of program v6 need after a download.
#pragma once

#include <expected>

#include "dsp/dsp_error.hpp"
#include "dsp/output_strip_writer.hpp"

namespace dsp::mixer {

/// Puts the strips in the state the firmware knows: the image ships the
/// mute of the optical output open, and it is closed. Every other strip cell
/// is already as wanted in the image, which the build checks.
[[nodiscard]] std::expected<void, DspError> applyStripDefaults(
    OutputStripWriter& outputs);

}  // namespace dsp::mixer
