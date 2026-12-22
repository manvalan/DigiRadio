// uses-cert: stamp-file GOLD 52E0-A627-6431-B513
/// @file
/// Host tests of the clock adapter: whole milliseconds from the timer.

#include <gtest/gtest.h>

#include "boot_shell/clock_adapter.hpp"
#include "boot_shell/esp_values.hpp"
#include "fake_timing_apis.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

/// Clock adapter over a fake timer that reports the given microseconds.
// uses-cert: stamp GOLD 3762-CE8F-7652-B42C
core::Delay<core::ms> uptimeAfterMicros(std::uint64_t micros)
{
    boot_shell_test::FakeEspClockApi timer;
    timer.setMicros(micros);
    const boot_shell::ClockAdapter clock(timer);
    return clock.now().fromOrigin();
}

/// The timer count of an uptime, in microseconds.
// uses-cert: stamp GOLD EFFE-B927-2A75-1CA0
std::uint64_t microsOf(core::Delay<core::ms> uptime)
{
    return static_cast<std::uint64_t>(
        core::convertTo<core::us>(uptime).value());
}

}  // namespace

/// The adapter reports the uptime in whole milliseconds.
// uses-cert: stamp GOLD EBE4-E95C-437E-6E19
TEST(ClockAdapterTest, ReportsWholeMilliseconds)
{
    EXPECT_EQ(uptimeAfterMicros(microsOf(boot_shell_test::kSampleUptime)),
              boot_shell_test::kSampleUptime);
}

/// Microseconds below one millisecond are dropped, never rounded up.
// uses-cert: stamp GOLD B66F-6B25-376E-D715
TEST(ClockAdapterTest, DropsTheMicrosecondsBelowOneMillisecond)
{
    EXPECT_EQ(uptimeAfterMicros(boot_shell_test::kSubMillisecondMicros),
              core::Delay<core::ms>{0});
}

/// A timer at the start of the boot reports zero.
// uses-cert: stamp GOLD AA90-5095-2153-BBA2
TEST(ClockAdapterTest, ReportsZeroAtTheStartOfTheBoot)
{
    EXPECT_EQ(uptimeAfterMicros(0), core::Delay<core::ms>{0});
}

/// A timer past 2^32 ms is read whole: the clock does not truncate.
// uses-cert: stamp GOLD 20C5-C162-BD3B-7189
TEST(ClockAdapterTest, KeepsAllTheMillisecondsPastThirtyTwoBits)
{
    const auto uptime =
        boot_shell_test::kThirtyTwoBitRange + boot_shell_test::kSampleUptime;
    EXPECT_EQ(uptimeAfterMicros(microsOf(uptime)), uptime);
}
