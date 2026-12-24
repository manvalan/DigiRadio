// uses-cert: stamp-file GOLD C37A-E27E-1974-89AB
/// @file
/// Host tests of the curve of the v6 equalizer.

#include <gtest/gtest.h>

#include "dsp/eq_curve.hpp"
#include "eq_curve_test_values.hpp"

namespace {

using dsp::CurveBandType;
using dsp::test::bandOf;
using dsp::test::flatCurve;
using dsp::test::stageAt;

/// The boost of a flat curve with one band put in the middle.
// uses-cert: stamp GOLD 51AB-625D-7AA0-D4B0
core::Level<core::ddB> boostWith(CurveBandType type,
                                 core::Level<core::ddB> gain)
{
    const auto curve = flatCurve().withBand(
        stageAt(dsp::test::kMiddleStage), bandOf(type, gain));
    return dsp::largestBoost(curve).value();
}

}  // namespace

/// Another band goes in its stage only, and the curve it came from stays.
// uses-cert: stamp GOLD 1F78-1C3C-D9E5-C7FA
TEST(EqCurve, WithBandChangesOneStage)
{
    const auto flat = flatCurve();
    const auto raised =
        bandOf(CurveBandType::LowShelf, dsp::test::kSmallBoost);
    const auto changed =
        flat.withBand(stageAt(dsp::test::kLastStage), raised);
    EXPECT_EQ(changed.band(stageAt(dsp::test::kLastStage)), raised);
    EXPECT_EQ(changed.band(stageAt(dsp::test::kFirstStage)),
              flat.band(stageAt(dsp::test::kFirstStage)));
    EXPECT_NE(changed, flat);
    EXPECT_EQ(flat, flatCurve());
}

/// A curve that only cuts, or does nothing, asks for no room.
// uses-cert: stamp GOLD DD74-F8CC-6F99-7AAB
TEST(EqCurveBoost, NoneWhenNothingRaises)
{
    EXPECT_EQ(dsp::largestBoost(flatCurve()).value(), dsp::test::kFlatGain);
    EXPECT_EQ(boostWith(CurveBandType::Peak, dsp::test::kSomeCut),
              dsp::test::kFlatGain);
}

/// Peaks and shelves count.
// uses-cert: stamp GOLD 976B-C201-944B-E911
TEST(EqCurveBoost, PeaksAndShelvesCount)
{
    for (const auto type : {CurveBandType::Peak, CurveBandType::LowShelf,
                            CurveBandType::HighShelf}) {
        EXPECT_EQ(boostWith(type, dsp::test::kTopBoost),
                  dsp::test::kTopBoost);
    }
}

/// A shape that ignores the gain never boosts.
// uses-cert: stamp GOLD 24FD-D724-5A1A-C093
TEST(EqCurveBoost, FiltersWithoutGainNeverBoost)
{
    for (const auto type : {CurveBandType::HighPass, CurveBandType::LowPass,
                            CurveBandType::Notch}) {
        EXPECT_EQ(boostWith(type, dsp::test::kTopBoost),
                  dsp::test::kFlatGain);
    }
}

/// The highest one wins.
// uses-cert: stamp GOLD 8AF1-9E7D-307C-9C67
TEST(EqCurveBoost, TheHighestOfTheBands)
{
    const auto curve =
        flatCurve()
            .withBand(stageAt(dsp::test::kFirstStage),
                      bandOf(CurveBandType::Peak, dsp::test::kBigBoost))
            .withBand(stageAt(dsp::test::kLastStage),
                      bandOf(CurveBandType::Peak, dsp::test::kSmallBoost));
    EXPECT_EQ(dsp::largestBoost(curve).value(), dsp::test::kBigBoost);
}
