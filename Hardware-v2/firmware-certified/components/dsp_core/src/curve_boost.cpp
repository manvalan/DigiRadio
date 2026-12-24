// uses-cert: stamp-file GOLD DA23-2E12-FC54-060F
/// @file
/// The boost of a whole curve.

#include "dsp/curve_boost.hpp"

#include <algorithm>
#include <cmath>

#include "dsp/curve_boost_constants.hpp"
#include "dsp/eq_curve_constants.hpp"
#include "dsp/eq_designer.hpp"

namespace dsp {

namespace {

/// The boost of a curve that raises nothing.
constexpr mixer::EqBoost kNoBoost =
    mixer::EqBoost::fixed(mixer::kUnityLevel);

/// The point of the grid that many steps up.
// uses-cert: stamp GOLD A619-FC26-5212-8495
ProbeFrequency gridPoint(int step)
{
    const double octaves =
        static_cast<double>(step) / kBoostPointsPerOctave;
    const double hertz = kBoostGridLow.value() * std::exp2(octaves);
    return {std::min(hertz,
                     static_cast<double>(kBoostGridHigh.value()))};
}

/// What the filters do together at that point, in dB.
// uses-cert: stamp GOLD 56C8-32F2-E7C6-F052
double cascadeDb(const CurveFilters& filters, ProbeFrequency at)
{
    double total = 0;
    for (const Biquad& filter : filters) {
        total += responseAt(filter, at, kCurveSampleRate).decibels;
    }
    return total;
}

/// The highest of the cascade over the grid, never below 0 dB.
// uses-cert: stamp GOLD F7B7-A350-E9BB-EE10
double peakDb(const CurveFilters& filters)
{
    double most = 0;
    for (int step = 0; step <= kBoostGridSteps; ++step) {
        most = std::max(most, cascadeDb(filters, gridPoint(step)));
    }
    return most;
}

/// The boost for that peak: rounded up, inside its range.
// uses-cert: stamp GOLD 0818-00D6-374B-9157
mixer::EqBoost boostFor(double peak)
{
    const double top = mixer::EqBoostRange::kMax.value();
    const double tenths = std::ceil(peak * core::ddB::Scale::den -
                                    kBoostRoundingSlackTenths);
    const core::Level<core::ddB> kept{static_cast<core::ddB::Rep>(
        std::clamp(tenths, static_cast<double>(0), top))};
    return mixer::EqBoost::make(kept).value_or(kNoBoost);
}

}  // namespace

// uses-cert: stamp GOLD E257-4065-8686-29AA
mixer::EqBoost largestBoost(const EqCurve& curve)
{
    return boostFor(peakDb(designCurve(curve)));
}

}  // namespace dsp
