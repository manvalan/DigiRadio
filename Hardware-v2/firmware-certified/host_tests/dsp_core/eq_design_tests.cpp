// uses-cert: stamp-file GOLD 265C-5692-F7E0-99B3
/// @file
/// Host tests of the parametric EQ design: peaking filter, band validation,
/// stages and the 8.24 words in memory order.

#include <algorithm>
#include <cstddef>

#include <gtest/gtest.h>

#include "dsp/biquad.hpp"
#include "dsp/eq_settings.hpp"
#include "dsp/eq_words.hpp"
#include "dsp_test_constants.hpp"
#include "eq_test_constants.hpp"

namespace {

/// Checks the five coefficients of a filter against expected ones.
// uses-cert: stamp GOLD 6EE7-D5E8-6C7F-A00D
void expectNear(const dsp::Biquad& found, const dsp::Biquad& wanted)
{
    EXPECT_NEAR(found.b0, wanted.b0, dsp::test::kEqTolerance);
    EXPECT_NEAR(found.b1, wanted.b1, dsp::test::kEqTolerance);
    EXPECT_NEAR(found.b2, wanted.b2, dsp::test::kEqTolerance);
    EXPECT_NEAR(found.a1, wanted.a1, dsp::test::kEqTolerance);
    EXPECT_NEAR(found.a2, wanted.a2, dsp::test::kEqTolerance);
}

/// The reference filter of the test constants.
// uses-cert: stamp GOLD E4EE-555E-F83B-4702
dsp::Biquad referenceFilter()
{
    return dsp::peaking(dsp::test::kEqRateHz, dsp::test::kRefCenterHz,
                        dsp::test::kRefQ, dsp::test::kRefGainDb);
}

}  // namespace

/// 0 dB changes nothing: b0 is 1 and every other coefficient 0.
// uses-cert: stamp GOLD 0B4E-8326-4A8E-F618
TEST(EqDesign, ZeroGainIsTheIdentity)
{
    expectNear(dsp::peaking(dsp::test::kEqRateHz, dsp::test::kRefCenterHz,
                            dsp::test::kRefQ, 0),
               {1, 0, 0, 0, 0});
}

/// The cookbook filter, normalised by a0.
// uses-cert: stamp GOLD 4859-75C3-96A9-9369
TEST(EqDesign, PeakingMatchesTheCookbook)
{
    expectNear(referenceFilter(),
               {dsp::test::kRefB0, dsp::test::kRefB1, dsp::test::kRefB2,
                dsp::test::kRefA1, dsp::test::kRefA2});
}

/// The feedback terms are added by the program, so a1 is positive here and
/// a2 negative, the opposite of the cookbook.
// uses-cert: stamp GOLD 5E96-44DC-48F0-7124
TEST(EqDesign, FeedbackTermsCarryTheProgramSign)
{
    const auto filter = referenceFilter();
    EXPECT_GT(filter.a1, 0);
    EXPECT_LT(filter.a2, 0);
}

/// Every limit is accepted and kept.
// uses-cert: stamp GOLD A93A-4114-9A1F-CB7B
TEST(EqBand, LimitsAreAccepted)
{
    for (const auto& band : dsp::test::kGoodBands) {
        const auto made = dsp::EqBandSetting::make(
            band.centerHz, band.q, band.gainDb);
        ASSERT_TRUE(made) << band.centerHz;
        EXPECT_EQ(made->centerHz(), band.centerHz);
        EXPECT_EQ(made->q(), band.q);
        EXPECT_EQ(made->gainDb(), band.gainDb);
    }
}

/// Anything outside a range or not finite is a bad argument.
// uses-cert: stamp GOLD 102A-DACE-AE9C-C3F3
TEST(EqBand, OutOfRangeAndNotFiniteAreRefused)
{
    for (const auto& band : dsp::test::kBadBands) {
        const auto made = dsp::EqBandSetting::make(
            band.centerHz, band.q, band.gainDb);
        ASSERT_FALSE(made) << band.centerHz << ' ' << band.q << ' '
                           << band.gainDb;
        EXPECT_EQ(made.error(), dsp::DspError::BadArgument);
    }
}

/// Stages 0 to 9 exist; only stage 0 is locked.
// uses-cert: stamp GOLD 7B96-8868-C906-9B9A
TEST(EqStage, TenStagesAndTheFirstIsLocked)
{
    for (std::size_t index = 0; index < dsp::test::kEqStages; ++index) {
        const auto stage = dsp::EqStage::make(index);
        ASSERT_TRUE(stage) << index;
        EXPECT_EQ(stage->index(), index);
        EXPECT_EQ(stage->locked(), index == dsp::test::kLockedStage);
    }
    const auto beyond = dsp::EqStage::make(dsp::test::kEqStages);
    ASSERT_FALSE(beyond);
    EXPECT_EQ(beyond.error(), dsp::DspError::BadArgument);
}

/// The words come in the memory order of the cells.
// uses-cert: stamp GOLD 74DA-895F-532A-E5BA
TEST(EqWords, FollowTheMemoryOrder)
{
    const auto words = dsp::eqWords(referenceFilter());
    ASSERT_TRUE(words);
    EXPECT_TRUE(std::ranges::equal(*words, dsp::test::kRefWords));
}

/// A coefficient that would saturate or is not a number is refused.
// uses-cert: stamp GOLD 8A1D-3CBE-A4B9-C99A
TEST(EqWords, SaturationAndNanAreRefused)
{
    for (const double bad :
         {dsp::test::kTooBig, -dsp::test::kTooBig, dsp::test::kNan}) {
        const auto words = dsp::eqWords({1, 0, 0, bad, 0});
        ASSERT_FALSE(words) << bad;
        EXPECT_EQ(words.error(), dsp::DspError::BadArgument);
    }
}

/// A pole on or outside the unit circle is refused, at every edge of the
/// stability triangle.
// uses-cert: stamp GOLD E899-23C4-6CEA-1CD7
TEST(EqWords, UnstableFiltersAreRefused)
{
    for (const dsp::Biquad& filter : dsp::test::kUnstableFilters) {
        const auto words = dsp::eqWords(filter);
        ASSERT_FALSE(words) << filter.a1 << " " << filter.a2;
        EXPECT_EQ(words.error(), dsp::DspError::Unstable);
    }
}

/// One LSB inside the triangle is still a stable filter.
// uses-cert: stamp GOLD 955E-682D-0F7A-B20E
TEST(EqWords, FiltersJustInsideTheTriangleAreAccepted)
{
    for (const dsp::Biquad& filter : dsp::test::kBarelyStableFilters) {
        EXPECT_TRUE(dsp::eqWords(filter)) << filter.a1 << " " << filter.a2;
    }
}
