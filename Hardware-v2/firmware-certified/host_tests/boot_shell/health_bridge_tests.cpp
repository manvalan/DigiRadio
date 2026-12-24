// uses-cert: stamp-file GOLD 457E-FFE4-0355-93AF
/// @file
/// Host tests of the health bridge: reads go to the bound source, and a read
/// before the binding is a zeroed health.

#include <gtest/gtest.h>

#include "../boot_core/fakes_io.hpp"
#include "../instant_at.hpp"
#include "boot/health_report.hpp"
#include "boot_shell/health_bridge.hpp"
#include "shell_test_constants.hpp"

namespace {

using test_time::at;

/// Health report with the given uptime and nothing else set.
// uses-cert: stamp GOLD F0AD-2983-59E5-604A
boot::HealthReport reportWithUptime(core::Delay<core::ms> uptime)
{
    boot::HealthReport report{};
    report.snapshot.uptime = at(uptime);
    return report;
}

}  // namespace

/// Before any binding the bridge reports a zeroed health.
// uses-cert: stamp GOLD 8A27-481A-E46A-353D
TEST(HealthBridgeTest, UnboundReadIsZeroed)
{
    const boot_shell::HealthBridge bridge;
    const boot::HealthReport report = bridge.report();
    EXPECT_EQ(report.snapshot.uptime, at(core::Delay<core::ms>{0}));
    EXPECT_FALSE(report.snapshot.wifiConnected);
    EXPECT_FALSE(report.confirmed);
}

/// Once bound, every read is the bound source's report.
// uses-cert: stamp GOLD 169A-8FC8-CF89-70F8
TEST(HealthBridgeTest, BoundReadIsTheSourceReport)
{
    fakes::FakeHealthSource source;
    source.setReport(reportWithUptime(boot_shell_test::kSampleUptime));
    boot_shell::HealthBridge bridge;
    bridge.bind(source);
    EXPECT_EQ(bridge.report().snapshot.uptime,
              at(boot_shell_test::kSampleUptime));
}
