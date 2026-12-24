// uses-cert: stamp-file GOLD E193-EC9D-7B33-D6B4
/// @file
/// How a trim moves. Values only: no function lives here.
#pragma once

namespace dsp {

/// Largest change of the trim in one write.
constexpr double kTrimGlideStepDb = 1.0;

/// Excess over a step that is only rounding of the gains.
constexpr double kTrimGlideSlackDb = 1e-9;

}  // namespace dsp
