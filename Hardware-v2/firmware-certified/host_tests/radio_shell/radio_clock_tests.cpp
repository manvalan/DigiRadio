// uses-cert: stamp-file GOLD 46E0-586D-1996-1A45
/// @file
/// Host tests of the radio clock.

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "fake_timing_apis.hpp"
#include "radio_shell/radio_clock.hpp"
#include "radio_shell_test_constants.hpp"

/// The uptime is whole milliseconds, also past the 32-bit range.
// uses-cert: stamp GOLD 210C-C8FE-A2C4-6CEE
TEST(RadioClockTest, ReportsWholeMillisecondsOn64Bits)
{
    boot_shell_test::FakeEspClockApi timer;
    timer.setMicros(radio_shell_test::kUptimePast32BitsMs
                        * boot_shell::kMicrosPerMilli
                    + radio_shell_test::kPartialMilliMicros);
    const radio_shell::RadioClock clock(timer);
    EXPECT_EQ(clock.nowMs(), radio_shell_test::kUptimePast32BitsMs);
}
