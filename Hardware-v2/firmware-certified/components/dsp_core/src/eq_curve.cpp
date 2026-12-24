// uses-cert: stamp-file GOLD E8C6-C611-F642-EC88
/// @file
/// The curve of the v6 equalizer.

#include "dsp/eq_curve.hpp"

#include <algorithm>

namespace dsp {

namespace {

/// The boost of a curve that raises nothing.
constexpr mixer::EqBoost kNoBoost =
    mixer::EqBoost::fixed(mixer::kUnityLevel);

/// True for the shapes whose gain can raise the signal.
// uses-cert: stamp GOLD 10FF-CF44-0D2C-FF89
bool usesGain(CurveBandType type)
{
    return type == CurveBandType::Peak || type == CurveBandType::LowShelf ||
           type == CurveBandType::HighShelf;
}

}  // namespace

// uses-cert: stamp GOLD 3D21-4246-17AD-B253
const CurveBand& EqCurve::band(core::EqStageIndex stage) const
{
    return bands_[stage.value()];
}

// uses-cert: stamp GOLD A177-FA49-08D4-A076
EqCurve EqCurve::withBand(core::EqStageIndex stage,
                          const CurveBand& band) const
{
    CurveBands bands = bands_;
    bands[stage.value()] = band;
    return EqCurve(bands);
}

// uses-cert: stamp GOLD 6137-1E16-5904-1ECB
mixer::EqBoost largestBoost(const EqCurve& curve)
{
    auto most = mixer::kUnityLevel;
    for (const CurveBand& band : curve.bands()) {
        if (usesGain(band.type)) {
            most = std::max(most, band.gain.value());
        }
    }
    return mixer::EqBoost::make(most).value_or(kNoBoost);
}

}  // namespace dsp
