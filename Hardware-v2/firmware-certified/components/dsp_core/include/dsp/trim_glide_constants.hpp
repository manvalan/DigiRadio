// uses-cert: stamp-file GOLD CC94-B7C6-15C9-5401
/// @file
/// How a trim moves. Values only: no function lives here.
#pragma once

namespace dsp {

/// Largest change of the trim in one write.
constexpr double kTrimGlideStepDb = 1.0;

/// Excess over a step that is only rounding of the gains.
constexpr double kTrimGlideSlackDb = 1e-9;

}  // namespace dsp
