// uses-cert: stamp-file GOLD 789C-F28B-6355-E3EF
/// @file
/// Host tests of what health says of the event loop.

#include <string>

#include <gtest/gtest.h>

#include "boot/health_render.hpp"

namespace {

/// The card of a report.
// uses-cert: stamp GOLD E573-8C45-4D25-878F
std::string cardOf(const boot::HealthReport& report)
{
    return boot::renderHealth(report, boot::BuildInfo{});
}

}  // namespace

/// An event loop that could not be created says so.
// uses-cert: stamp GOLD 5841-29D3-3472-0F36
TEST(HealthEventLoopTest, EventLoopFailedIsRendered)
{
    boot::HealthReport report{};
    report.radio.stack.eventLoop = boot::EventLoopStatus::Failed;
    const std::string json = cardOf(report);
    EXPECT_NE(json.find(R"("event_loop":"failed")"), std::string::npos)
        << json;
}

/// A BLE that waits for the event loop says why.
// uses-cert: stamp GOLD 1E6D-8D50-641D-1758
TEST(HealthEventLoopTest, BleWithoutEventLoopIsRendered)
{
    boot::HealthReport report{};
    report.radio.ble = boot::BleStatus::NoEventLoop;
    const std::string json = cardOf(report);
    EXPECT_NE(json.find(R"("ble":"no_event_loop")"), std::string::npos)
        << json;
}
