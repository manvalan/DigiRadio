// uses-cert: stamp-file GOLD B3A8-1525-8A5E-4DC8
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
// uses-cert: stamp GOLD 8F20-792B-A676-88DD
std::uint32_t ticksFor(std::uint32_t ms, std::uint32_t periodMs)
{
    FakeRtosTickApi rtos(periodMs);
    radio_shell::RadioDelay delay(rtos);
    delay.wait(core::Delay<core::ms>{ms});
    return rtos.waits().at(0);
}

}  // namespace

/// A wait shorter than a tick spans two: the first may end at once.
// uses-cert: stamp GOLD 42A6-1A75-029B-D42C
TEST(RadioDelayTest, WaitsTwoTicksForAWaitShorterThanATick)
{
    EXPECT_EQ(ticksFor(kShortWaitMs, kSlowTickMs), kShortSlowTicks);
}

/// A wait that ends inside a tick is rounded up, plus the spare tick.
// uses-cert: stamp GOLD 130C-F400-83E7-97CB
TEST(RadioDelayTest, RoundsUpToWholeTicksPlusOne)
{
    EXPECT_EQ(ticksFor(kUnevenWaitMs, kSlowTickMs), kUnevenSlowTicks);
}

/// A wait of whole ticks gets the spare tick too.
// uses-cert: stamp GOLD 0924-6DBA-8380-DA3C
TEST(RadioDelayTest, AddsTheSpareTickToAWholeNumberOfTicks)
{
    EXPECT_EQ(ticksFor(kEvenWaitMs, kSlowTickMs), kEvenSlowTicks);
}

/// At 1000 Hz a wait of n milliseconds asks for n + 1 ticks.
// uses-cert: stamp GOLD 1CC4-F34C-F6FC-6BB7
TEST(RadioDelayTest, AsksForOneSpareTickAtAThousandHertz)
{
    EXPECT_EQ(ticksFor(kShortWaitMs, kFastTickMs), kShortFastTicks);
}

/// A wait of zero asks for no tick at either rate.
// uses-cert: stamp GOLD 0B9C-257D-790B-B5E2
TEST(RadioDelayTest, AsksForNoTickForAZeroWait)
{
    EXPECT_EQ(ticksFor(0, kSlowTickMs), 0U);
    EXPECT_EQ(ticksFor(0, kFastTickMs), 0U);
}

/// Neither the rounding nor the spare tick overflows at the longest wait.
// uses-cert: stamp GOLD DD3E-5220-C2B0-F2C1
TEST(RadioDelayTest, KeepsTheLongestWaitWithoutOverflow)
{
    EXPECT_EQ(ticksFor(kLongestWaitMs, kSlowTickMs), kLongestSlowTicks);
    EXPECT_EQ(ticksFor(kLongestWaitMs, kFastTickMs), kLongestFastTicks);
}
