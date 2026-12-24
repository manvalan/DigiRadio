// uses-cert: stamp-file GOLD 3410-EDBC-71A5-27D8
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
// uses-cert: stamp GOLD 58D5-9AE0-35E3-2151
core::Delay<core::ms> uptimeAfterMicros(std::uint64_t micros)
{
    boot_shell_test::FakeEspClockApi timer;
    timer.setMicros(micros);
    const boot_shell::ClockAdapter clock(timer);
    return clock.now().fromOrigin();
}

/// The timer count of an uptime, in microseconds.
// uses-cert: stamp GOLD CFC7-A7FA-9C2E-0B82
std::uint64_t microsOf(core::Delay<core::ms> uptime)
{
    return static_cast<std::uint64_t>(
        core::convertTo<core::us>(uptime).value());
}

}  // namespace

/// The adapter reports the uptime in whole milliseconds.
// uses-cert: stamp GOLD 322F-309D-21FA-9B60
TEST(ClockAdapterTest, ReportsWholeMilliseconds)
{
    EXPECT_EQ(uptimeAfterMicros(microsOf(boot_shell_test::kSampleUptime)),
              boot_shell_test::kSampleUptime);
}

/// Microseconds below one millisecond are dropped, never rounded up.
// uses-cert: stamp GOLD 2DDD-E34C-9AB8-8E91
TEST(ClockAdapterTest, DropsTheMicrosecondsBelowOneMillisecond)
{
    EXPECT_EQ(uptimeAfterMicros(boot_shell_test::kSubMillisecondMicros),
              core::Delay<core::ms>{0});
}

/// A timer at the start of the boot reports zero.
// uses-cert: stamp GOLD D9E8-8593-791E-61A2
TEST(ClockAdapterTest, ReportsZeroAtTheStartOfTheBoot)
{
    EXPECT_EQ(uptimeAfterMicros(0), core::Delay<core::ms>{0});
}

/// A timer past 2^32 ms is read whole: the clock does not truncate.
// uses-cert: stamp GOLD B0E6-86A4-94FE-2907
TEST(ClockAdapterTest, KeepsAllTheMillisecondsPastThirtyTwoBits)
{
    const auto uptime =
        boot_shell_test::kThirtyTwoBitRange + boot_shell_test::kSampleUptime;
    EXPECT_EQ(uptimeAfterMicros(microsOf(uptime)), uptime);
}
