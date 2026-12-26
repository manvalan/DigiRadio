// uses-cert: stamp-file GOLD C3E6-4F76-44C3-6E7B
/// @file
/// From the bands of a curve to their filters: the RBJ Audio EQ Cookbook.
/// Pure functions.
#pragma once

#include <array>

#include "core/profile_ranges.hpp"
#include "core/quantity.hpp"
#include "dsp/biquad.hpp"
#include "dsp/eq_curve.hpp"

namespace dsp {

/// The filters of a curve, one per stage.
using CurveFilters = std::array<Biquad, core::kEqStageCount>;

/// The filter of one band at that sample rate. The shelves take the Q form
/// of the slope; high-pass, low-pass and notch ignore the gain.
[[nodiscard]] Biquad designBand(const CurveBand& band,
                                core::Frequency<core::Hz> sampleRate);

/// The filters of the curve, from the first stage, at the rate of the DSP.
[[nodiscard]] CurveFilters designCurve(const EqCurve& curve);

}  // namespace dsp
