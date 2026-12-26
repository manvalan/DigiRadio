// uses-cert: stamp-file GOLD 030D-0936-17BE-28A6
/// @file
/// Bands and curves the curve tests are made of.
#pragma once

#include <cstdint>

#include "dsp/eq_curve.hpp"
#include "eq_curve_test_constants.hpp"

namespace dsp::test {

/// A band of that shape and gain at the test centre.
// uses-cert: stamp GOLD 4305-A9F7-ABD6-F3E8
inline dsp::CurveBand bandOf(dsp::CurveBandType type,
                             core::Level<core::ddB> gain)
{
    return {type, core::EqFrequency::make(kBandCentre).value(),
            core::QFactor::make(kBandQ).value(),
            core::EqGain::make(gain).value()};
}

/// Ten flat peaks.
// uses-cert: stamp GOLD FA05-51E2-39C8-81B8
inline dsp::EqCurve flatCurve()
{
    const auto flat = bandOf(dsp::CurveBandType::Peak, kFlatGain);
    return dsp::EqCurve(dsp::CurveBands{flat, flat, flat, flat, flat, flat,
                                        flat, flat, flat, flat});
}

/// The place of a stage.
// uses-cert: stamp GOLD FA9D-018F-A824-1A5A
inline core::EqStageIndex stageAt(std::uint8_t number)
{
    return core::EqStageIndex::make(number).value();
}

}  // namespace dsp::test
