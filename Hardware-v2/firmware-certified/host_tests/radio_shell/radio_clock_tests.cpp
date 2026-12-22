// uses-cert: stamp-file GOLD A319-1735-82A4-65E5
/// @file
/// Host tests of the radio clock.

#include <gtest/gtest.h>

#include "fake_timing_apis.hpp"
#include "radio_shell/radio_clock.hpp"
#include "radio_shell_test_constants.hpp"

/// The uptime is whole milliseconds, also past the 32-bit range.
// uses-cert: stamp GOLD FC7E-C6AA-8496-4754
TEST(RadioClockTest, ReportsWholeMillisecondsOn64Bits)
{
    boot_shell_test::FakeEspClockApi timer;
    timer.setMicros(radio_shell_test::kUptimePast32BitsMs
                        * radio_shell_test::kMicrosPerMilli
                    + radio_shell_test::kPartialMilliMicros);
    const radio_shell::RadioClock clock(timer);
    EXPECT_EQ(clock.nowMs(), radio_shell_test::kUptimePast32BitsMs);
}
