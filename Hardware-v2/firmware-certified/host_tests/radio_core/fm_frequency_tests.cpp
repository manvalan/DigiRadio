// uses-cert: stamp-file GOLD 761B-CECD-16CD-97E1
/// @file
/// Host tests of the FM frequency value.

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "fm_test_constants.hpp"
#include "radio/fm_frequency.hpp"

/// The band edges and channels inside, also on the 50 kHz grid used by
/// Italian stations, are accepted.
// uses-cert: stamp GOLD 6898-DDC1-8285-4499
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
// uses-cert: stamp GOLD A7AD-EFB9-6AC7-C11C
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
// uses-cert: stamp GOLD 00F3-A19B-4C3D-CF84
TEST(FmFrequency, GivesChipUnits)
{
    const auto frequency =
        radio_test::fmAt(radio_test::kMidKhz);
    ASSERT_TRUE(frequency.has_value());
    EXPECT_EQ(frequency->chipUnits(), radio_test::kMidChipUnits);
}

/// Two channels are equal when their frequencies are.
// uses-cert: stamp GOLD 9437-B82B-3664-1500
TEST(FmFrequency, ComparesByFrequency)
{
    EXPECT_EQ(*radio_test::fmAt(radio_test::kMidKhz),
              *radio_test::fmAt(radio_test::kMidKhz));
    EXPECT_NE(*radio_test::fmAt(radio_test::kMidKhz),
              *radio_test::fmAt(radio_test::kLowKhz));
}
