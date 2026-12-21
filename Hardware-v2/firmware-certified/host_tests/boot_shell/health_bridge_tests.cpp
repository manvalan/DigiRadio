// uses-cert: stamp-file GOLD CD66-198E-0EB4-5222
/// @file
/// Host tests of the health bridge: reads go to the bound source, and a read
/// before the binding is a zeroed health.

#include <gtest/gtest.h>

#include "../boot_core/fakes_io.hpp"
#include "boot/health_report.hpp"
#include "boot_shell/health_bridge.hpp"
#include "shell_test_constants.hpp"

namespace {

/// Health report with the given uptime and nothing else set.
// uses-cert: stamp GOLD 4FFD-BC82-3004-50F4
boot::HealthReport reportWithUptime(std::uint32_t uptimeMs)
{
    boot::HealthReport report{};
    report.snapshot.uptimeMs = uptimeMs;
    return report;
}

}  // namespace

/// Before any binding the bridge reports a zeroed health.
// uses-cert: stamp GOLD 128C-33D5-21BC-BB32
TEST(HealthBridgeTest, UnboundReadIsZeroed)
{
    const boot_shell::HealthBridge bridge;
    const boot::HealthReport report = bridge.report();
    EXPECT_EQ(report.snapshot.uptimeMs, 0U);
    EXPECT_FALSE(report.snapshot.wifiConnected);
    EXPECT_FALSE(report.confirmed);
}

/// Once bound, every read is the bound source's report.
// uses-cert: stamp GOLD E17C-C72F-2573-073D
TEST(HealthBridgeTest, BoundReadIsTheSourceReport)
{
    fakes::FakeHealthSource source;
    source.setReport(reportWithUptime(boot_shell_test::kSampleUptimeMs));
    boot_shell::HealthBridge bridge;
    bridge.bind(source);
    EXPECT_EQ(bridge.report().snapshot.uptimeMs,
              boot_shell_test::kSampleUptimeMs);
}
