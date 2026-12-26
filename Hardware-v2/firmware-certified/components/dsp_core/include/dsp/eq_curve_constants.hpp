// uses-cert: stamp-file GOLD 81CD-12C2-5CE1-CB11
/// @file
/// The rate the bands of a curve are designed for. Values only: no function
/// lives here.
#pragma once

#include "core/quantity.hpp"
#include "dsp/eq_constants.hpp"

namespace dsp {

/// Sample rate of the DSP program.
constexpr core::Frequency<core::Hz> kCurveSampleRate{
    static_cast<core::Hz::Rep>(kEqSampleRateHz)};

}  // namespace dsp
