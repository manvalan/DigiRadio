// uses-cert: stamp-file GOLD 52CB-5686-1AAB-92F2
/// @file
/// Host tests of the clock adapter: whole milliseconds from the timer.

#include <gtest/gtest.h>

#include "boot_shell/clock_adapter.hpp"
#include "boot_shell/esp_values.hpp"
#include "fake_timing_apis.hpp"
#include "shell_test_constants.hpp"

namespace {

/// Clock adapter over a fake timer that reports the given microseconds.
// uses-cert: stamp GOLD 62D8-3468-2CEF-43DD
std::uint32_t uptimeAfterMicros(std::uint64_t micros)
{
    boot_shell_test::FakeEspClockApi timer;
    timer.setMicros(micros);
    const boot_shell::ClockAdapter clock(timer);
    return clock.nowMs();
}

}  // namespace

/// The adapter reports the uptime in whole milliseconds.
// uses-cert: stamp GOLD 66CC-CCD8-298E-1886
TEST(ClockAdapterTest, ReportsWholeMilliseconds)
{
    EXPECT_EQ(uptimeAfterMicros(boot_shell_test::kSampleUptimeMs
                                * boot_shell::kMicrosPerMilli),
              boot_shell_test::kSampleUptimeMs);
}

/// Microseconds below one millisecond are dropped, never rounded up.
// uses-cert: stamp GOLD C16E-F43C-BDB2-BCF5
TEST(ClockAdapterTest, DropsTheMicrosecondsBelowOneMillisecond)
{
    EXPECT_EQ(uptimeAfterMicros(boot_shell_test::kSubMillisecondMicros),
              0U);
}

/// A timer at the start of the boot reports zero.
// uses-cert: stamp GOLD BCE2-C29A-84AE-A192
TEST(ClockAdapterTest, ReportsZeroAtTheStartOfTheBoot)
{
    EXPECT_EQ(uptimeAfterMicros(0), 0U);
}
