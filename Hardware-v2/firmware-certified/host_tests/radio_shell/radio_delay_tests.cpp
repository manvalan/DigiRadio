// uses-cert: stamp-file GOLD 5284-9B7B-42E6-9D92
/// @file
/// Host tests of the radio delay: the tick arithmetic.

#include <cstdint>
#include <gtest/gtest.h>

#include "fake_rtos_tick_api.hpp"
#include "radio_shell/radio_delay.hpp"
#include "radio_shell_test_constants.hpp"

namespace {

using namespace radio_shell_test;

/// Ticks that one wait asks for, with a tick of the given period.
// uses-cert: stamp GOLD B99C-622F-25DB-8F7C
std::uint32_t ticksFor(std::uint32_t ms, std::uint32_t periodMs)
{
    FakeRtosTickApi rtos(periodMs);
    radio_shell::RadioDelay delay(rtos);
    delay.waitMs(ms);
    return rtos.waits().at(0);
}

}  // namespace

/// A wait shorter than a tick still waits one tick.
// uses-cert: stamp GOLD 2FCF-7F94-3017-705D
TEST(RadioDelayTest, WaitsOneTickForAWaitShorterThanATick)
{
    EXPECT_EQ(ticksFor(kShortWaitMs, kSlowTickMs), 1U);
}

/// A wait that ends inside a tick is rounded up.
// uses-cert: stamp GOLD 2EBB-615F-AB2E-62FB
TEST(RadioDelayTest, RoundsUpToWholeTicks)
{
    EXPECT_EQ(ticksFor(kUnevenWaitMs, kSlowTickMs), kUnevenSlowTicks);
}

/// A wait of whole ticks gets no extra tick.
// uses-cert: stamp GOLD 7E79-7274-B489-F22F
TEST(RadioDelayTest, KeepsAWholeNumberOfTicks)
{
    EXPECT_EQ(ticksFor(kEvenWaitMs, kSlowTickMs), kEvenSlowTicks);
}

/// At 1000 Hz a millisecond is a tick.
// uses-cert: stamp GOLD 5337-43B8-0544-A1FD
TEST(RadioDelayTest, CountsOneTickPerMillisecondAtAThousandHertz)
{
    EXPECT_EQ(ticksFor(kShortWaitMs, kFastTickMs), kShortWaitMs);
}

/// A wait of zero asks for no tick.
// uses-cert: stamp GOLD E9F2-482C-CA9A-2F4C
TEST(RadioDelayTest, AsksForNoTickForAZeroWait)
{
    EXPECT_EQ(ticksFor(0, kSlowTickMs), 0U);
}

/// The rounding does not overflow at the longest wait.
// uses-cert: stamp GOLD FB2B-3EE9-1064-65B4
TEST(RadioDelayTest, RoundsTheLongestWaitWithoutOverflow)
{
    EXPECT_EQ(ticksFor(kLongestWaitMs, kSlowTickMs), kLongestSlowTicks);
}
