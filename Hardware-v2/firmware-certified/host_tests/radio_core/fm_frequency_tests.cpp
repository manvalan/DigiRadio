// uses-cert: stamp-file GOLD 6276-461F-DDED-356C
/// @file
/// Host tests of the FM frequency value.

#include <gtest/gtest.h>

#include "fm_test_constants.hpp"
#include "radio/fm_frequency.hpp"

/// The band edges and channels inside, also on the 50 kHz grid used by
/// Italian stations, are accepted.
// uses-cert: stamp GOLD DAA6-1FF7-B609-A1A9
TEST(FmFrequency, AcceptsChannelsOfTheBand)
{
    for (const auto khz : {radio_test::kLowKhz, radio_test::kMidKhz,
                           radio_test::kHalfChannelKhz,
                           radio_test::kHighKhz}) {
        const auto frequency = radio::FmFrequency::fromKHz(khz);
        ASSERT_TRUE(frequency.has_value());
        EXPECT_EQ(frequency->kHz(), khz);
    }
}

/// Outside the band or between channels is a bad argument.
// uses-cert: stamp GOLD E3E3-E770-4DF5-283C
TEST(FmFrequency, RefusesOutOfBandAndOffGrid)
{
    for (const auto khz : {radio_test::kBelowBandKhz,
                           radio_test::kAboveBandKhz,
                           radio_test::kOffGridKhz}) {
        const auto frequency = radio::FmFrequency::fromKHz(khz);
        ASSERT_FALSE(frequency.has_value());
        EXPECT_EQ(frequency.error(), radio::RadioError::BadArgument);
    }
}

/// The chip counts in 10 kHz.
// uses-cert: stamp GOLD A79D-ACED-99D2-6069
TEST(FmFrequency, GivesChipUnits)
{
    const auto frequency =
        radio::FmFrequency::fromKHz(radio_test::kMidKhz);
    ASSERT_TRUE(frequency.has_value());
    EXPECT_EQ(frequency->chipUnits(), radio_test::kMidChipUnits);
}
