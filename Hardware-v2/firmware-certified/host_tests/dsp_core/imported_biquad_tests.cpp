// uses-cert: stamp-file GOLD 55F2-6A73-F310-9941
/// @file
/// Host tests of the import of a stage from a room-correction tool.

#include <gtest/gtest.h>

#include <type_traits>

#include "biquad_response.hpp"
#include "correction_test_constants.hpp"
#include "dsp/eq_designer.hpp"
#include "dsp/fixed_point.hpp"
#include "dsp/imported_biquad.hpp"
#include "eq_designer_test_constants.hpp"

namespace {

using dsp::test::magnitudeDb;

static_assert(!std::is_constructible_v<dsp::Biquad, dsp::ImportedBiquad>);
static_assert(!std::is_constructible_v<dsp::ImportedBiquad, dsp::Biquad>);

/// The peak as the tool exports it.
constexpr dsp::ImportedBiquad kPeak{
    dsp::test::kRewB0, dsp::test::kRewB1, dsp::test::kRewB2,
    dsp::test::kRewA1, dsp::test::kRewA2};

/// The same peak by this code's designer.
// uses-cert: stamp GOLD A7D0-CB34-D841-9FE4
dsp::Biquad designedPeak()
{
    const dsp::CurveBand band{
        dsp::CurveBandType::Peak,
        core::EqFrequency::make(dsp::test::kRewCentre).value(),
        core::QFactor::make(dsp::test::kRewQ).value(),
        core::EqGain::make(dsp::test::kRewGain).value()};
    return dsp::designBand(band, dsp::kCurveSampleRate);
}

/// The filter the words of a stage stand for.
// uses-cert: stamp GOLD 3AE9-3155-8495-20DC
dsp::Biquad filterOfWords(const dsp::EqWords& words)
{
    return {dsp::fromFixed824(words[dsp::kEqSlotB0]),
            dsp::fromFixed824(words[dsp::kEqSlotB1]),
            dsp::fromFixed824(words[dsp::kEqSlotB2]),
            dsp::fromFixed824(words[dsp::kEqSlotA1]),
            dsp::fromFixed824(words[dsp::kEqSlotA2])};
}

}  // namespace

/// The imported stage, words and all, responds as the designed band does.
// uses-cert: stamp GOLD ADC5-2930-8399-3BDA
TEST(ImportedBiquad, RespondsAsTheDesignedFilter)
{
    const auto words = dsp::importCoeffs(kPeak);
    ASSERT_TRUE(words);
    const auto stage = filterOfWords(words->words());
    for (const double hertz : dsp::test::kSweepHz) {
        const double expected = magnitudeDb(designedPeak(), hertz);
        EXPECT_NEAR(magnitudeDb(dsp::programBiquad(kPeak), hertz), expected,
                    dsp::test::kImportToleranceDb);
        EXPECT_NEAR(magnitudeDb(stage, hertz), expected,
                    dsp::test::kImportToleranceDb);
    }
}

/// An unstable imported stage is refused as any other.
// uses-cert: stamp GOLD C90E-6E16-10FF-D1F6
TEST(ImportedBiquad, RefusesAnUnstableStage)
{
    const auto made =
        dsp::importCoeffs({1, 0, 0, 0, dsp::test::kRadiusOutside});
    ASSERT_FALSE(made);
    EXPECT_EQ(made.error(), dsp::CoeffError::Unstable);
}
