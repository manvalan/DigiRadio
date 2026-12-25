// uses-cert: stamp-file GOLD BA19-602C-92AF-F6CE
/// @file
/// Host tests of the words of one safe stage.

#include <gtest/gtest.h>

#include <cmath>
#include <limits>

#include "correction_test_constants.hpp"
#include "dsp/biquad_coeffs.hpp"
#include "dsp/eq_curve_constants.hpp"
#include "dsp/eq_designer.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/fixed_point.hpp"
#include "eq_designer_test_constants.hpp"

namespace {

using dsp::BiquadCoeffs;
using dsp::CoeffError;

/// A filter with two real poles, the feedback added.
// uses-cert: stamp GOLD 6CDB-E9F0-6A1D-30CA
dsp::Biquad realPoles(double first, double second)
{
    return {1, 0, 0, first + second, -first * second};
}

/// A filter with a complex pair of poles of that radius.
// uses-cert: stamp GOLD 7215-9ED3-1B31-C4F4
dsp::Biquad polePair(double radius)
{
    return {1, 0, 0, 2 * radius * std::cos(dsp::test::kPoleAngle),
            -radius * radius};
}

/// Checks that the filter is refused for that reason.
// uses-cert: stamp GOLD 376E-AA8E-A590-502D
void expectRefused(const dsp::Biquad& filter, CoeffError why)
{
    const auto made = BiquadCoeffs::make(filter);
    ASSERT_FALSE(made);
    EXPECT_EQ(made.error(), why);
}

}  // namespace

/// Poles just inside the circle are accepted, complex or real, either side.
// uses-cert: stamp GOLD A4DD-574C-4D23-46A2
TEST(BiquadCoeffs, AcceptsPolesInsideTheCircle)
{
    using namespace dsp::test;
    EXPECT_TRUE(BiquadCoeffs::make(polePair(kRadiusInside)));
    EXPECT_TRUE(
        BiquadCoeffs::make(realPoles(kRadiusInside, kOtherPole)));
    EXPECT_TRUE(
        BiquadCoeffs::make(realPoles(-kRadiusInside, -kOtherPole)));
}

/// A pole on the circle, or closer to it than the margin, is refused.
// uses-cert: stamp GOLD 8D9E-405A-5E59-A575
TEST(BiquadCoeffs, RefusesPolesOnTheCircle)
{
    using namespace dsp::test;
    expectRefused(polePair(kRadiusOn), CoeffError::Unstable);
    for (const double radius : {kRadiusOn, kRadiusWithinMargin}) {
        expectRefused(realPoles(radius, kOtherPole), CoeffError::Unstable);
        expectRefused(realPoles(-radius, -kOtherPole),
                      CoeffError::Unstable);
    }
    expectRefused(polePair(kRadiusWithinMargin), CoeffError::Unstable);
}

/// Poles outside the circle are refused.
// uses-cert: stamp GOLD 1721-F25F-687B-AF2F
TEST(BiquadCoeffs, RefusesPolesOutsideTheCircle)
{
    using namespace dsp::test;
    expectRefused(polePair(kRadiusOutside), CoeffError::Unstable);
    expectRefused(realPoles(kRadiusOutside, kOtherPole),
                  CoeffError::Unstable);
}

/// A term that 8.24 cannot hold is refused, wherever it is.
// uses-cert: stamp GOLD BC1D-571A-FBE4-7C8A
TEST(BiquadCoeffs, RefusesTermsOutOfRange)
{
    using Limits = std::numeric_limits<double>;
    for (const double bad : {dsp::test::kTooLargeTerm, Limits::quiet_NaN(),
                             Limits::infinity()}) {
        expectRefused({bad, 0, 0, 0, 0}, CoeffError::OutOfRange);
        expectRefused({1, 0, 0, bad, 0}, CoeffError::OutOfRange);
        expectRefused({1, 0, 0, 0, bad}, CoeffError::OutOfRange);
    }
}

/// The pass-through stage is b0 = 1 and nothing else.
// uses-cert: stamp GOLD B531-1E43-CC7F-37F2
TEST(BiquadCoeffs, PassThroughIsUnity)
{
    const auto unity = BiquadCoeffs::make({1, 0, 0, 0, 0});
    ASSERT_TRUE(unity);
    EXPECT_EQ(BiquadCoeffs::passThrough(), *unity);
    EXPECT_EQ(BiquadCoeffs{}, *unity);
}

/// The words are in the order the EQ writer already uses.
// uses-cert: stamp GOLD 75C4-A3AA-01A2-D2E4
TEST(BiquadCoeffs, HoldsTheWordsInCellOrder)
{
    using namespace dsp::test;
    const dsp::Biquad filter{kDistinctB0, kDistinctB1, kDistinctB2,
                             kDistinctA1, kDistinctA2};
    const auto made = BiquadCoeffs::make(filter);
    ASSERT_TRUE(made);
    const auto expected = dsp::eqWords(filter);
    ASSERT_TRUE(expected);
    EXPECT_EQ(made->words(), *expected);
    EXPECT_EQ(made->words()[dsp::kEqSlotB0],
              dsp::toFixed824(kDistinctB0).value());
    EXPECT_EQ(made->words()[dsp::kEqSlotA2],
              dsp::toFixed824(kDistinctA2).value());
}

/// Two stages are equal when their words are.
// uses-cert: stamp GOLD 34D7-FD99-8AA1-C491
TEST(BiquadCoeffs, ComparesByWords)
{
    const auto half =
        BiquadCoeffs::make({dsp::test::kHalfGain, 0, 0, 0, 0});
    ASSERT_TRUE(half);
    EXPECT_EQ(*half, *half);
    EXPECT_NE(*half, BiquadCoeffs::passThrough());
}

/// The margin refuses no filter the equalizer itself designs.
// uses-cert: stamp GOLD C706-494C-D8D0-214A
TEST(BiquadCoeffs, AcceptsEveryFactoryCurve)
{
    for (const auto preset : dsp::test::kEveryPreset) {
        for (const auto& filter :
             dsp::designCurve(dsp::factoryCurve(preset))) {
            EXPECT_TRUE(BiquadCoeffs::make(filter));
        }
    }
}
