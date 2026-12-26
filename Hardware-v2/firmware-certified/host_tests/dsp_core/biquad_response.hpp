// uses-cert: stamp-file GOLD 6FDC-67CF-4515-05A6
/// @file
/// Frequency response of a filter, for the tests.
#pragma once

#include "dsp/biquad.hpp"
#include "dsp/eq_curve_constants.hpp"

namespace dsp::test {

/// |H| in dB at that frequency, at the rate of the DSP.
// uses-cert: stamp GOLD 35CE-0D93-3AF5-1E0C
inline double magnitudeDb(const dsp::Biquad& filter, double hertz)
{
    return dsp::responseAt(filter, {hertz}, dsp::kCurveSampleRate).decibels;
}

}  // namespace dsp::test
