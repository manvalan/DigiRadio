// uses-cert: stamp-file GOLD 1CA9-12F8-5FF1-0D23
/// @file
/// Host tests of the queries, bodies and answers of the trial routes.

#include <cstdint>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "api/trial_codec.hpp"
#include "trial_api_test_constants.hpp"

/// Hexadecimal and decimal numbers of 16 bits are read; others are not.
// uses-cert: stamp GOLD 5C82-2C1D-417A-BA72
TEST(TrialCodec, ReadsHexAndDecimal)
{
    EXPECT_EQ(api::parseTrialNumber(trial_api_test::kHexText),
              trial_api_test::kNumber);
    EXPECT_EQ(api::parseTrialNumber(trial_api_test::kDecimalText),
              trial_api_test::kNumber);
    EXPECT_EQ(api::parseTrialNumber(trial_api_test::kTooBigText),
              std::nullopt);
    EXPECT_EQ(api::parseTrialNumber(trial_api_test::kNotANumber),
              std::nullopt);
    EXPECT_EQ(api::parseTrialNumber(""), std::nullopt);
}

/// The address comes from "addr=" among the pairs of the query.
// uses-cert: stamp GOLD E1ED-B2F2-5688-7CC9
TEST(TrialCodec, ReadsTheAddressOfTheQuery)
{
    EXPECT_EQ(api::parseTrialQueryAddress(trial_api_test::kQuery),
              trial_api_test::kNumber);
    EXPECT_EQ(api::parseTrialQueryAddress(trial_api_test::kQueryWithout),
              std::nullopt);
}

/// A body names the address and the value, as numbers or texts.
// uses-cert: stamp GOLD 83A0-CC86-DDD2-5441
TEST(TrialCodec, ReadsTheBodyOfAWrite)
{
    const auto write = api::parseTrialWrite(trial_api_test::kWriteBody);
    ASSERT_TRUE(write.has_value());
    EXPECT_EQ(write->address, trial_api_test::kNumber);
    EXPECT_EQ(write->value, trial_api_test::kValue);
    EXPECT_EQ(api::parseTrialWrite(trial_api_test::kNoValueBody),
              std::nullopt);
    EXPECT_EQ(api::parseTrialWrite(trial_api_test::kNegativeBody),
              std::nullopt);
}

/// A property is written with its value in hexadecimal too.
// uses-cert: stamp GOLD ED55-88CA-2FC1-B26C
TEST(TrialCodec, WritesAPropertyWithItsHex)
{
    EXPECT_EQ(api::serializeTrialProperty(
                  {trial_api_test::kNumber, trial_api_test::kValue}),
              trial_api_test::kPropertyAnswer);
}

/// The state lists the writes of each band and the fallback.
// uses-cert: stamp GOLD 75F8-F429-3B59-2117
TEST(TrialCodec, WritesTheState)
{
    api::PropertyTrialState state;
    state.dab.items.front() = {trial_api_test::kNumber,
                               trial_api_test::kValue};
    state.dab.count = 1;
    EXPECT_EQ(api::serializeTrialState(state),
              trial_api_test::kStateAnswer);
}

/// The signal names every field, FAST_DECT among them.
// uses-cert: stamp GOLD 5FAC-8D70-AC6B-3178
TEST(TrialCodec, WritesTheSignal)
{
    api::TrialSignal signal;
    signal.dab = api::TrialDabSignal{};
    signal.dab->lock.fastDetect = trial_api_test::kFastDetect;
    EXPECT_EQ(api::serializeTrialSignal(signal),
              trial_api_test::kDabSignalAnswer);
}

/// Both bands are written, with the FIB errors and the FM offset.
// uses-cert: stamp GOLD B204-3F6A-FED8-F15F
TEST(TrialCodec, WritesBothSignals)
{
    api::TrialSignal signal;
    signal.dab = api::TrialDabSignal{};
    signal.dab->fic.fibErrors = trial_api_test::kFibErrors;
    signal.fm = api::TrialFmSignal{};
    signal.fm->freqOffset = trial_api_test::kFreqOffset;
    EXPECT_EQ(api::serializeTrialSignal(signal),
              trial_api_test::kBothSignalsAnswer);
}
