// uses-cert: stamp-file GOLD 5FB2-F27E-9A4B-BB4A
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

// uses-cert: stamp GOLD 3EB3-1FC6-DD57-BB31
TEST(MeterLevelTest, FullScaleIsZero)
{
    EXPECT_EQ(meterLevel(ParamWord{kFullScale}).value(), 0);
}

// uses-cert: stamp GOLD 2586-0DD0-05C9-A447
TEST(MeterLevelTest, HalfAndATenthOfFullScale)
{
    EXPECT_EQ(meterLevel(ParamWord{kHalfScale}), kHalfScaleLevel);
    EXPECT_EQ(meterLevel(ParamWord{kTenthScale}), kTenthScaleLevel);
}

// uses-cert: stamp GOLD 4E43-1896-558D-49BC
TEST(MeterLevelTest, SilenceAndTheSmallestWordsAreTheFloor)
{
    EXPECT_EQ(meterLevel(ParamWord{0}), kFloorLevel);
    EXPECT_EQ(meterLevel(ParamWord{1}), kFloorLevel);
}

// uses-cert: stamp GOLD 11CC-99A1-03EE-598A
TEST(MeterLevelTest, TheSignIsIgnored)
{
    EXPECT_EQ(meterLevel(ParamWord{-kHalfScale}), kHalfScaleLevel);
    EXPECT_EQ(meterLevel(ParamWord{-kFullScale}).value(), 0);
}

// uses-cert: stamp GOLD 03F0-FDF6-A6FF-063E
TEST(MeterLevelTest, TheMostNegativeWordIsAboveFullScale)
{
    const auto least = std::numeric_limits<std::int32_t>::min();
    EXPECT_EQ(meterLevel(ParamWord{least}), kWordLimitLevel);
}

}  // namespace
