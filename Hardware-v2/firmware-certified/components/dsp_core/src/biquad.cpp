// uses-cert: stamp-file GOLD F9FE-514D-89CE-6EF2
/// @file
/// Design of the biquad filters of the parametric EQ and their response.

#include "dsp/biquad.hpp"

#include <cmath>
#include <complex>
#include <numbers>

#include "dsp/dsp_constants.hpp"
#include "dsp/eq_constants.hpp"

namespace dsp {

namespace {

/// Normalises the cookbook's peaking terms by a0; boost is alpha times the
/// amplitude and cut is alpha over it.
// uses-cert: stamp GOLD C168-AA00-AC0A-5697
Biquad normalised(double cosine, double boost, double cut)
{
    const double a0 = 1 + cut;
    const double middle = -2 * cosine / a0;
    // The feedback terms change sign: the program adds them.
    return {(1 + boost) / a0, middle, (1 - boost) / a0, -middle,
            -(1 - cut) / a0};
}

}  // namespace

// uses-cert: stamp GOLD 96E5-D448-64BC-C84D
ResponseGain responseAt(const Biquad& filter, ProbeFrequency at,
                        core::Frequency<core::Hz> sampleRate)
{
    const double omega =
        2 * std::numbers::pi * at.hertz / sampleRate.value();
    const std::complex<double> delay = std::polar(1.0, -omega);
    const std::complex<double> forward =
        filter.b0 + delay * (filter.b1 + delay * filter.b2);
    const std::complex<double> back =
        1.0 - delay * (filter.a1 + delay * filter.a2);
    return {kDbDivisor * std::log10(std::abs(forward / back))};
}

// uses-cert: stamp GOLD 850B-9D78-418F-52BB
Biquad peaking(
    double sampleRateHz, double centerHz, double q, double gainDb)
{
    if (gainDb == 0) {
        return {1, 0, 0, 0, 0};
    }
    const double amplitude = std::pow(kDbBase, gainDb / kEqPeakingDbDivisor);
    const double omega = 2 * std::numbers::pi * centerHz / sampleRateHz;
    const double alpha = std::sin(omega) / (2 * q);
    return normalised(
        std::cos(omega), alpha * amplitude, alpha / amplitude);
}

}  // namespace dsp
