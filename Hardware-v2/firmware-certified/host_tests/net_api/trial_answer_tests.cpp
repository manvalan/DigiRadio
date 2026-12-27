// uses-cert: stamp-file GOLD 7314-03C8-14AE-6F87
/// @file
/// Host tests of the answers of the trial routes that the first tests left
/// open: the band of a DAB write, the fallback, the dBuV of TEST_GET_RSSI,
/// the hexadecimal letters, and bodies a write refuses.

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "api/trial_codec.hpp"
#include "trial_api_test_constants.hpp"

/// A write kept for DAB says so.
// uses-cert: stamp GOLD BB10-5441-3188-B10B
TEST(TrialAnswers, DabWriteNamesItsBand)
{
    const api::TrialWrite write{
        {trial_api_test::kNumber, trial_api_test::kValue},
        api::TunerBand::Dab};
    EXPECT_NE(api::serializeTrialWrite(write).find(trial_api_test::kDabBand),
              std::string::npos);
}

/// A boot that fell back to the factory values shows it.
// uses-cert: stamp GOLD EC51-1C36-7452-A792
TEST(TrialAnswers, StateShowsTheFallback)
{
    api::PropertyTrialState state{};
    state.fallback = true;
    EXPECT_NE(api::serializeTrialState(state).find(
                  trial_api_test::kFallbackOn),
              std::string::npos);
}

/// The dBuV of TEST_GET_RSSI are its 8.8 value divided by 256.
// uses-cert: stamp GOLD 76DA-939E-6BD4-A23A
TEST(TrialAnswers, RssiInDbuv)
{
    EXPECT_NE(api::serializeTrialRssi(trial_api_test::kNegativeRssiQ8)
                  .find(trial_api_test::kNegativeDbuv),
              std::string::npos);
}

/// The hex of a value is written with capital letters.
// uses-cert: stamp GOLD 67D2-B669-CDAC-8AF2
TEST(TrialAnswers, HexHasCapitalLetters)
{
    EXPECT_EQ(api::serializeTrialProperty(
                  {trial_api_test::kNumber, trial_api_test::kLetterValue}),
              trial_api_test::kLetterAnswer);
}

/// An address past 16 bits or an empty text is no write.
// uses-cert: stamp GOLD 5EE0-FA4F-4B1E-E6AC
TEST(TrialAnswers, WriteRefusesTooBigAndEmpty)
{
    EXPECT_FALSE(api::parseTrialWrite(trial_api_test::kTooBigBody)
                     .has_value());
    EXPECT_FALSE(api::parseTrialWrite(trial_api_test::kEmptyTextBody)
                     .has_value());
}
