// uses-cert: stamp-file GOLD 1FEA-3CC0-188B-CF9D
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
// uses-cert: stamp GOLD 8531-5B30-A29B-328C
std::uint32_t ticksFor(std::uint32_t ms, std::uint32_t periodMs)
{
    FakeRtosTickApi rtos(periodMs);
    radio_shell::RadioDelay delay(rtos);
    delay.wait(core::Delay<core::ms>{ms});
    return rtos.waits().at(0);
}

}  // namespace

/// A wait shorter than a tick spans two: the first may end at once.
// uses-cert: stamp GOLD 4894-B929-0B1A-D142
TEST(RadioDelayTest, WaitsTwoTicksForAWaitShorterThanATick)
{
    EXPECT_EQ(ticksFor(kShortWaitMs, kSlowTickMs), kShortSlowTicks);
}

/// A wait that ends inside a tick is rounded up, plus the spare tick.
// uses-cert: stamp GOLD E875-664E-FDB4-8CB5
TEST(RadioDelayTest, RoundsUpToWholeTicksPlusOne)
{
    EXPECT_EQ(ticksFor(kUnevenWaitMs, kSlowTickMs), kUnevenSlowTicks);
}

/// A wait of whole ticks gets the spare tick too.
// uses-cert: stamp GOLD F1C3-E882-8DA9-A4B3
TEST(RadioDelayTest, AddsTheSpareTickToAWholeNumberOfTicks)
{
    EXPECT_EQ(ticksFor(kEvenWaitMs, kSlowTickMs), kEvenSlowTicks);
}

/// At 1000 Hz a wait of n milliseconds asks for n + 1 ticks.
// uses-cert: stamp GOLD 79D2-C4C6-4784-AE59
TEST(RadioDelayTest, AsksForOneSpareTickAtAThousandHertz)
{
    EXPECT_EQ(ticksFor(kShortWaitMs, kFastTickMs), kShortFastTicks);
}

/// A wait of zero asks for no tick at either rate.
// uses-cert: stamp GOLD A299-8FDC-91EA-51B1
TEST(RadioDelayTest, AsksForNoTickForAZeroWait)
{
    EXPECT_EQ(ticksFor(0, kSlowTickMs), 0U);
    EXPECT_EQ(ticksFor(0, kFastTickMs), 0U);
}

/// Neither the rounding nor the spare tick overflows at the longest wait.
// uses-cert: stamp GOLD C22A-B130-627D-0217
TEST(RadioDelayTest, KeepsTheLongestWaitWithoutOverflow)
{
    EXPECT_EQ(ticksFor(kLongestWaitMs, kSlowTickMs), kLongestSlowTicks);
    EXPECT_EQ(ticksFor(kLongestWaitMs, kFastTickMs), kLongestFastTicks);
}
