// uses-cert: stamp-file GOLD DA10-D73B-9E9C-45AD
/// @file
/// Frequency response of a filter, for the tests.
#pragma once

#include <cmath>
#include <complex>
#include <numbers>

#include "dsp/biquad.hpp"
#include "dsp/dsp_constants.hpp"
#include "dsp/eq_constants.hpp"

namespace dsp::test {

/// |H| in dB at that frequency, the feedback being added as the program does.
// uses-cert: stamp GOLD ECBB-79B1-C51B-17CC
inline double magnitudeDb(const dsp::Biquad& filter, double hertz)
{
    const double omega =
        2 * std::numbers::pi * hertz / dsp::kEqSampleRateHz;
    const std::complex<double> delay = std::polar(1.0, -omega);
    const std::complex<double> forward =
        filter.b0 + delay * (filter.b1 + delay * filter.b2);
    const std::complex<double> back =
        1.0 - delay * (filter.a1 + delay * filter.a2);
    return dsp::kDbDivisor * std::log10(std::abs(forward / back));
}

}  // namespace dsp::test
