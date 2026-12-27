// uses-cert: stamp-file GOLD FC9F-17A4-7D6F-C02B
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
// uses-cert: stamp GOLD DA3B-8ADF-86B8-2968
TEST(TrialCodec, WritesTheState)
{
    api::TrialState state;
    state.dab.items.front() = {trial_api_test::kNumber,
                               trial_api_test::kValue};
    state.dab.count = 1;
    EXPECT_EQ(api::serializeTrialState(state),
              trial_api_test::kStateAnswer);
}
