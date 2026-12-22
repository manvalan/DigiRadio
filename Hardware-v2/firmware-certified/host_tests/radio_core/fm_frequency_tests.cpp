// uses-cert: stamp-file GOLD 6299-01D6-FFE5-4692
/// @file
/// Host tests of the FM frequency value.

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "fm_test_constants.hpp"
#include "radio/fm_frequency.hpp"

/// The band edges and channels inside, also on the 50 kHz grid used by
/// Italian stations, are accepted.
// uses-cert: stamp GOLD F44A-462B-2652-A3A4
TEST(FmFrequency, AcceptsChannelsOfTheBand)
{
    for (const auto khz : {radio_test::kLowKhz, radio_test::kMidKhz,
                           radio_test::kHalfChannelKhz,
                           radio_test::kHighKhz}) {
        const auto frequency = radio_test::fmAt(khz);
        ASSERT_TRUE(frequency.has_value());
        EXPECT_EQ(frequency->frequency(), radio_test::kiloHertz(khz));
    }
}

/// Outside the band or between channels is a bad argument.
// uses-cert: stamp GOLD D985-9E26-F9B1-3FAC
TEST(FmFrequency, RefusesOutOfBandAndOffGrid)
{
    for (const auto khz : {radio_test::kBelowBandKhz,
                           radio_test::kAboveBandKhz,
                           radio_test::kOffGridKhz}) {
        const auto frequency = radio_test::fmAt(khz);
        ASSERT_FALSE(frequency.has_value());
        EXPECT_EQ(frequency.error(), radio::RadioError::BadArgument);
    }
}

/// The chip counts in 10 kHz.
// uses-cert: stamp GOLD AC08-6506-88D4-F89E
TEST(FmFrequency, GivesChipUnits)
{
    const auto frequency =
        radio_test::fmAt(radio_test::kMidKhz);
    ASSERT_TRUE(frequency.has_value());
    EXPECT_EQ(frequency->chipUnits(), radio_test::kMidChipUnits);
}

/// Two channels are equal when their frequencies are.
// uses-cert: stamp GOLD 1829-31BC-A471-9214
TEST(FmFrequency, ComparesByFrequency)
{
    EXPECT_EQ(*radio_test::fmAt(radio_test::kMidKhz),
              *radio_test::fmAt(radio_test::kMidKhz));
    EXPECT_NE(*radio_test::fmAt(radio_test::kMidKhz),
              *radio_test::fmAt(radio_test::kLowKhz));
}
