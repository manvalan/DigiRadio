// uses-cert: stamp-file GOLD A566-9C39-7602-3CBF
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

// uses-cert: stamp GOLD 6388-8154-B51F-6615
TEST(DelayTicks, ZeroWaitStillSleepsOneTick)
{
    EXPECT_EQ(delayTicks(0, kSlowRate), 1U);
}

// uses-cert: stamp GOLD 4DEF-648D-A734-9732
TEST(DelayTicks, WaitShorterThanATickRoundsUpToOne)
{
    EXPECT_EQ(delayTicks(1, kSlowRate), 1U);
}

// uses-cert: stamp GOLD 5A6E-BB67-1FCF-AB52
TEST(DelayTicks, ExactTickIsNotRoundedUp)
{
    EXPECT_EQ(delayTicks(kTickAtSlowRateMs, kSlowRate), 1U);
}

// uses-cert: stamp GOLD 8FCD-30A7-CDDE-970C
TEST(DelayTicks, PartOfASecondTickRoundsUp)
{
    EXPECT_EQ(delayTicks(kJustOverOneTickMs, kSlowRate), 2U);
}

// uses-cert: stamp GOLD A8D0-7D8A-5EC4-B2D1
TEST(DelayTicks, OneTickPerMillisecondAtTheFastRate)
{
    EXPECT_EQ(delayTicks(kShortWaitMs, kFastRate), kShortWaitMs);
}

// uses-cert: stamp GOLD 2CA2-2235-A849-6EED
TEST(DelayTicks, LargestWaitDoesNotOverflow)
{
    EXPECT_EQ(delayTicks(kLargest, kFastRate), kLargest);
}

// uses-cert: stamp GOLD 7BE4-00F1-3E54-D18E
TEST(DelayTicks, CountThatDoesNotFitIsHeldAtTheLargest)
{
    EXPECT_EQ(delayTicks(kLargest, kFastRate + kFastRate), kLargest);
}

}  // namespace
