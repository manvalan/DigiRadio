// uses-cert: stamp-file GOLD 1937-30C5-E709-32CC
/// @file
/// The curve of the v6 equalizer.

#include "dsp/eq_curve.hpp"

namespace dsp {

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

}  // namespace dsp
