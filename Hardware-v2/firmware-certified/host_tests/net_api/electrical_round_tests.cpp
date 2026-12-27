// uses-cert: stamp-file GOLD C0DD-7164-190F-AD86
/// @file
/// A whole round of the power monitor with the history and the electrical
/// route beside it: the chips see the same bus as without them.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "electrical_test_constants.hpp"
#include "electrical_test_support.hpp"
#include "measurement_test_constants.hpp"
#include "monitor_rig.hpp"
#include "power/status_fanout.hpp"

using power_test::at;

namespace {

using power_test::kExpectedPollMs;
using power_test::kStartMs;
using power_test::MonitorRig;

/// Everything that reached the two buses.
// uses-cert: stamp GOLD B862-FF5B-ED5D-8877
struct Traffic {
    /// Registers of the charger read.
    std::vector<std::uint8_t> reads{};
    /// Registers of the charger written.
    std::vector<std::uint8_t> writes{};
    /// Calls to the gauge.
    std::vector<std::string> gauge{};

    /// Same traffic.
    [[nodiscard]] bool operator==(const Traffic&) const = default;
};

/// The traffic of a rig so far.
// uses-cert: stamp GOLD C8D4-FB09-D4AA-E341
Traffic trafficOf(const MonitorRig& rig)
{
    Traffic traffic{.gauge = rig.gaugeBus.calls()};
    for (const power::ChargerRegister reg : rig.bus.reads()) {
        traffic.reads.push_back(reg.value());
    }
    for (const auto& write : rig.bus.writes()) {
        traffic.writes.push_back(write.reg.value());
    }
    return traffic;
}

/// Some rounds of a minute and more, with a finished conversion in each.
// uses-cert: stamp GOLD D65C-D40A-CDF3-19D3
void poll(MonitorRig& rig, api_test::ElectricalRig& electrical)
{
    rig.addGauge();
    for (std::uint32_t round = 0; round < api_test::kRounds; ++round) {
        rig.bus.setByte(power::kRegAdcControl,
                        power_test::kAdcControlResetByte);
        electrical.samples.clock.ms = round * kExpectedPollMs;
        ASSERT_TRUE(rig.monitor.poll(at(kStartMs + round * kExpectedPollMs))
                        .has_value());
    }
}

}  // namespace

// uses-cert: stamp GOLD AF1D-A874-F75F-0CEE
TEST(ElectricalRound, AddsNoI2cReadAndNoWriteToAWholeRound)
{
    MonitorRig alone;
    MonitorRig watched;
    api_test::ElectricalRig unused;
    api_test::ElectricalRig electrical;
    power::StatusFanout both{electrical.status, electrical.samples.sampler};
    watched.monitor.observe({.status = &both});

    poll(alone, unused);
    poll(watched, electrical);
    const std::string body = electrical.get("history=1").body;

    EXPECT_EQ(trafficOf(watched), trafficOf(alone));
    EXPECT_GT(trafficOf(watched).reads.size(), 0U);
    EXPECT_EQ(electrical.samples.size(), 2U);
    EXPECT_TRUE(api_test::holds(body, R"("voltage_gauge")"));
}
