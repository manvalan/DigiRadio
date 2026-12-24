// uses-cert: stamp-file GOLD 8858-E763-C434-34FD
/// @file
/// How much a whole curve raises the signal. Pure function.
#pragma once

#include "dsp/eq_curve.hpp"
#include "dsp/headroom_rule.hpp"

namespace dsp {

/// The peak of the response of the ten filters together over the audible
/// band, so that bands that overlap add up; rounded up to the tenth of dB,
/// none when nothing rises, and no more than the top of EqBoost.
[[nodiscard]] mixer::EqBoost largestBoost(const EqCurve& curve);

}  // namespace dsp
