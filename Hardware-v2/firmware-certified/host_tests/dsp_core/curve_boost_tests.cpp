// uses-cert: stamp-file GOLD D8AD-6193-A677-7CE8
/// @file
/// Host tests of the boost of a whole curve.

#include <gtest/gtest.h>

#include "curve_boost_test_constants.hpp"
#include "dsp/curve_boost.hpp"
#include "dsp/factory_presets.hpp"
#include "eq_curve_test_values.hpp"

namespace {

using dsp::CurveBandType;
using dsp::test::bandOf;
using dsp::test::flatCurve;
using dsp::test::stageAt;

/// The flat curve with one band of that shape in the middle stage.
// uses-cert: stamp GOLD 3376-39C1-86AA-5B45
dsp::EqCurve curveWith(CurveBandType type, core::Level<core::ddB> gain)
{
    return flatCurve().withBand(stageAt(dsp::test::kMiddleStage),
                                bandOf(type, gain));
}

/// The boost of that curve.
// uses-cert: stamp GOLD 2C86-B7E8-C176-E78E
core::Level<core::ddB> boostOf(const dsp::EqCurve& curve)
{
    return dsp::largestBoost(curve).value();
}

/// The curve with a second peak of that gain an octave above the first.
// uses-cert: stamp GOLD C831-1C12-BDE5-E399
dsp::EqCurve neighbours(core::Level<core::ddB> gain)
{
    auto upper = bandOf(CurveBandType::Peak, gain);
    upper.frequency =
        core::EqFrequency::make(dsp::test::kNextCentre).value();
    return curveWith(CurveBandType::Peak, gain)
        .withBand(stageAt(dsp::test::kLastStage), upper);
}

}  // namespace

/// A flat curve asks for no room.
// uses-cert: stamp GOLD 4404-745D-EF14-F54F
TEST(CurveBoost, NoneWhenFlat)
{
    EXPECT_EQ(boostOf(flatCurve()), dsp::test::kFlatGain);
}

/// One peak alone boosts by its gain.
// uses-cert: stamp GOLD 4BCB-8277-59E6-A823
TEST(CurveBoost, OnePeakBoostsByItsGain)
{
    const auto boost = boostOf(
        curveWith(CurveBandType::Peak, dsp::test::kSingleBoost));
    EXPECT_NEAR(boost.value(), dsp::test::kSingleBoost.value(),
                dsp::test::kBoostToleranceTenths);
}

/// Neighbouring bands add up.
// uses-cert: stamp GOLD B45D-D155-0A0D-508D
TEST(CurveBoost, NeighboursAddUp)
{
    EXPECT_GT(boostOf(neighbours(dsp::test::kSingleBoost)),
              dsp::test::kSingleBoost);
}

/// The boost stops at the top of its range.
// uses-cert: stamp GOLD 7470-1CF0-2D87-69B9
TEST(CurveBoost, StopsAtTheTopOfTheRange)
{
    EXPECT_EQ(boostOf(neighbours(dsp::test::kDoubleBoost)),
              dsp::mixer::EqBoostRange::kMax);
}

/// Cuts never ask for room.
// uses-cert: stamp GOLD F6F3-48E2-CCCF-AC5E
TEST(CurveBoost, NoneWhenEverythingCuts)
{
    const auto cut = bandOf(CurveBandType::Peak, dsp::test::kSomeCut);
    const dsp::EqCurve curve(dsp::CurveBands{cut, cut, cut, cut, cut, cut,
                                             cut, cut, cut, cut});
    EXPECT_EQ(boostOf(curve), dsp::test::kFlatGain);
}

/// A notch ignores its gain and never boosts.
// uses-cert: stamp GOLD B2C9-7EA1-C16D-4F73
TEST(CurveBoost, ANotchNeverBoosts)
{
    EXPECT_EQ(
        boostOf(curveWith(CurveBandType::Notch, dsp::test::kTopBoost)),
        dsp::test::kFlatGain);
}

/// A narrow pass filter boosts by its resonance, whatever its gain says.
// uses-cert: stamp GOLD B44D-6217-5A3F-8E5D
TEST(CurveBoost, TheResonanceOfAPassCounts)
{
    for (const auto type :
         {CurveBandType::HighPass, CurveBandType::LowPass}) {
        EXPECT_GT(boostOf(curveWith(type, dsp::test::kFlatGain)),
                  dsp::test::kFlatGain);
    }
}

/// The factory presets ask for the room of their whole curve.
// uses-cert: stamp GOLD 511E-C1B3-8511-4AF4
TEST(CurveBoost, FactoryPresets)
{
    for (const auto& row : dsp::test::kFactoryBoosts) {
        const auto boost = boostOf(dsp::factoryCurve(row.preset));
        EXPECT_NEAR(boost.value(), row.boost.value(),
                    dsp::test::kBoostToleranceTenths)
            << static_cast<int>(row.preset);
    }
}
