// uses-cert: stamp-file GOLD 0909-2FCE-0DD1-CF4C
/// @file
/// Design of the biquad filters of the parametric EQ.

#include "dsp/biquad.hpp"

#include <cmath>
#include <numbers>

#include "dsp/dsp_constants.hpp"
#include "dsp/eq_constants.hpp"

namespace dsp {

namespace {

/// Normalises the cookbook's peaking terms by a0; boost is alpha times the
/// amplitude and cut is alpha over it.
// uses-cert: stamp GOLD B5AD-D6E0-2690-8B76
Biquad normalised(double cosine, double boost, double cut)
{
    const double a0 = 1 + cut;
    const double middle = -2 * cosine / a0;
    // The feedback terms change sign: the program adds them.
    return {(1 + boost) / a0, middle, (1 - boost) / a0, -middle,
            -(1 - cut) / a0};
}

}  // namespace

// uses-cert: stamp GOLD 3871-3AFC-1B57-C52D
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
