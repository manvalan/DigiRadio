// uses-cert: stamp-file GOLD 4935-8C04-FC1A-8093
/// @file
/// The reading of a meter as a level below full scale.

#include <gtest/gtest.h>

#include <limits>

#include "dsp/meter_level.hpp"
#include "meter_test_constants.hpp"

namespace {

using dsp::meterLevel;
using dsp::ParamWord;
using namespace dsp::meter_test;

// uses-cert: stamp GOLD 8143-579B-1C02-C83D
TEST(MeterLevelTest, FullScaleIsZero)
{
    EXPECT_EQ(meterLevel(ParamWord{kFullScale}).value(), 0);
}

// uses-cert: stamp GOLD 2179-B3AE-CCB2-D085
TEST(MeterLevelTest, HalfAndATenthOfFullScale)
{
    EXPECT_EQ(meterLevel(ParamWord{kHalfScale}), kHalfScaleLevel);
    EXPECT_EQ(meterLevel(ParamWord{kTenthScale}), kTenthScaleLevel);
}

// uses-cert: stamp GOLD 0814-C21A-4FC8-E96D
TEST(MeterLevelTest, SilenceAndTheSmallestWordsAreTheFloor)
{
    EXPECT_EQ(meterLevel(ParamWord{0}), kFloorLevel);
    EXPECT_EQ(meterLevel(ParamWord{1}), kFloorLevel);
}

// uses-cert: stamp GOLD 128E-B3BA-EA0E-513A
TEST(MeterLevelTest, TheSignIsIgnored)
{
    EXPECT_EQ(meterLevel(ParamWord{-kHalfScale}), kHalfScaleLevel);
    EXPECT_EQ(meterLevel(ParamWord{-kFullScale}).value(), 0);
}

// uses-cert: stamp GOLD 4AD5-AFE7-289D-0646
TEST(MeterLevelTest, TheMostNegativeWordIsAboveFullScale)
{
    const auto least = std::numeric_limits<std::int32_t>::min();
    EXPECT_EQ(meterLevel(ParamWord{least}), kWordLimitLevel);
}

}  // namespace
