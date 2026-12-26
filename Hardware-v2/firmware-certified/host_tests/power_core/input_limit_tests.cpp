// uses-cert: stamp-file GOLD F370-CB41-D268-65E0
/// @file
/// Host tests of IDPM_LIM of REG13, which the round already reads.

#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "input_limit_test_constants.hpp"
#include "measurement_test_constants.hpp"
#include "monitor_rig.hpp"
#include "power/charger_status.hpp"

namespace {

using power_test::kExpectedPollMs;
using power_test::kStartMs;
using power_test::MonitorRig;

/// The limit the decoder gives for this byte of REG13.
// uses-cert: stamp GOLD 613E-0C34-9498-F057
std::int32_t limitOf(std::uint8_t byte)
{
    return power::inputCurrentLimitOf(power::ChargerByte{byte}).value();
}

/// The registers of the entries from a position on.
// uses-cert: stamp GOLD D980-2B6F-C236-4FDC
std::vector<std::uint8_t> readsFrom(const MonitorRig& rig, std::size_t first)
{
    std::vector<std::uint8_t> registers;
    for (std::size_t at = first; at < rig.bus.reads().size(); ++at) {
        registers.push_back(rig.bus.reads()[at].value());
    }
    return registers;
}

/// Two rounds, then a finished conversion, so that the next round is a
/// whole one.
// uses-cert: stamp GOLD 3998-90CD-2CF4-3D16
void settle(MonitorRig& rig)
{
    rig.addGauge();
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.poll(kStartMs + kExpectedPollMs).has_value());
    rig.bus.setByte(power::kRegAdcControl, power_test::kAdcControlResetByte);
}

}  // namespace

// uses-cert: stamp GOLD 58C4-617D-0E04-A2FD
TEST(InputCurrentLimit, IsTheFieldOfReg13InStepsOfFiftyMilliamperes)
{
    for (const auto& item : power_test::kLimitCases) {
        EXPECT_EQ(limitOf(item.byte), item.milliamperes)
            << static_cast<int>(item.byte);
    }
}

// uses-cert: stamp GOLD 7731-1D32-6574-DCCC
TEST(InputCurrentLimit, ReachesTheStatusOfTheRound)
{
    MonitorRig rig;
    rig.bus.setByte(power::kRegDpmStatus, power_test::kMiddleDpmByte);
    ASSERT_TRUE(rig.monitor.poll(kStartMs).has_value());
    ASSERT_TRUE(rig.monitor.last().reading->regulation.has_value());
    EXPECT_EQ(rig.monitor.last().reading->regulation->limit.value(),
              power_test::kMiddleLimitMa);
}

// uses-cert: stamp GOLD B4E0-4554-3193-F691
TEST(InputCurrentLimit, CostsNoExtraReadAndNoExtraWrite)
{
    MonitorRig rig;
    settle(rig);
    const std::size_t reads = rig.bus.reads().size();
    const std::size_t writes = rig.bus.writes().size();
    const std::size_t gauge = rig.gaugeBus.calls().size();

    ASSERT_TRUE(
        rig.monitor.poll(kStartMs + 2 * kExpectedPollMs).has_value());

    EXPECT_EQ(readsFrom(rig, reads),
              std::vector<std::uint8_t>(
                  power_test::kRoundChargerReads.begin(),
                  power_test::kRoundChargerReads.end()));
    ASSERT_EQ(rig.bus.writes().size() - writes,
              power_test::kRoundChargerWrites.size());
    EXPECT_EQ(rig.bus.writes().back().reg.value(),
              power_test::kRoundChargerWrites.front());
    EXPECT_EQ(rig.gaugeBus.calls().size() - gauge,
              power_test::kRoundGaugeCalls);
}
