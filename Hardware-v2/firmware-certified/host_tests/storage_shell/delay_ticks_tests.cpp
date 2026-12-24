// uses-cert: stamp-file GOLD 8585-F88D-4DD8-A593
/// @file
/// Rounding of a wait to scheduler ticks.

#include "storage_shell/delay_ticks.hpp"

#include <cstdint>
#include <limits>

#include <gtest/gtest.h>

#include "delay_ticks_test_constants.hpp"

namespace {

using storage_shell::delayTicks;
using namespace storage_shell_test;

// uses-cert: stamp GOLD 481F-2BE6-5690-C4E2
TEST(DelayTicks, ZeroWaitStillSleepsOneTick)
{
    EXPECT_EQ(delayTicks(0, kSlowRate), 1U);
}

// uses-cert: stamp GOLD C8AA-5C5A-2208-D62B
TEST(DelayTicks, WaitShorterThanATickRoundsUpToOne)
{
    EXPECT_EQ(delayTicks(1, kSlowRate), 1U);
}

// uses-cert: stamp GOLD 9796-6612-4133-3E0A
TEST(DelayTicks, ExactTickIsNotRoundedUp)
{
    EXPECT_EQ(delayTicks(kTickAtSlowRateMs, kSlowRate), 1U);
}

// uses-cert: stamp GOLD ECA5-21D1-E5E4-FFC6
TEST(DelayTicks, PartOfASecondTickRoundsUp)
{
    EXPECT_EQ(delayTicks(kJustOverOneTickMs, kSlowRate), 2U);
}

// uses-cert: stamp GOLD 8412-FB7B-257B-5774
TEST(DelayTicks, OneTickPerMillisecondAtTheFastRate)
{
    EXPECT_EQ(delayTicks(kShortWaitMs, kFastRate), kShortWaitMs);
}

// uses-cert: stamp GOLD 4BA2-0ED1-551F-F629
TEST(DelayTicks, LargestWaitDoesNotOverflow)
{
    EXPECT_EQ(delayTicks(kLargest, kFastRate), kLargest);
}

// uses-cert: stamp GOLD 4662-5AEC-4991-40BE
TEST(DelayTicks, CountThatDoesNotFitIsHeldAtTheLargest)
{
    EXPECT_EQ(delayTicks(kLargest, kFastRate + kFastRate), kLargest);
}

}  // namespace
