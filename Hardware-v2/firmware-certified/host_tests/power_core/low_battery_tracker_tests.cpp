// uses-cert: stamp-file GOLD 7FD0-A038-D3BC-E50A
/// @file
/// Host tests of the debounce and hysteresis of the low battery, and of
/// when a power status counts at all.

#include <gtest/gtest.h>

#include "battery_test_constants.hpp"
#include "power/low_battery_tracker.hpp"
#include "power_chapter_test_constants.hpp"

namespace {

using power::BatterySample;
using power::BatteryState;
using power_test::kOneSecond;

/// A tracker fed one sample a second.
// uses-cert: stamp GOLD 973A-64C2-AD83-D0E3
struct Fed {
    /// Feeds the sample for the seconds and keeps the last answer.
    // uses-cert: stamp GOLD 7895-2D05-CA0D-A895
    void run(const BatterySample& sample, int seconds)
    {
        for (int second = 0; second < seconds; ++second) {
            tracker.observe(sample, now);
            state = tracker.level();
            now = now + kOneSecond;
        }
    }

    /// Feeds the sample for a whole debounce.
    // uses-cert: stamp GOLD 0CB8-B01A-7C64-F79A
    void debounce(const BatterySample& sample)
    {
        run(sample, power_test::kSecondsBefore + 1);
    }

    power::LowBatteryTracker tracker;
    core::Instant<core::ms> now{power_test::kStart};
    BatteryState state{BatteryState::Unknown};
};

/// A status of a cell on the battery alone, with its gauge read.
// uses-cert: stamp GOLD F857-ADD7-CD50-46BA
power::PowerStatus statusOf(std::optional<power::VbusPresence> vbus)
{
    power::PowerStatus status;
    status.reading = power::ChargerReading{
        {power::ChargePhase::NotCharging, power::InputPower::NotGood, {}},
        vbus};
    status.level = power::BatteryLevel{
        power_test::kCutVoltage.cell, power::StateOfCharge{0}};
    return status;
}

}  // namespace

// uses-cert: stamp GOLD 58F1-CFBC-062B-BFA8
TEST(LowBatteryTracker, WarnsAfterThirtySecondsAndNotBefore)
{
    Fed fed;
    fed.run(power_test::kLowVoltage, power_test::kSecondsBefore);
    EXPECT_EQ(fed.state, BatteryState::Normal);
    fed.run(power_test::kLowVoltage, 1);
    EXPECT_EQ(fed.state, BatteryState::Low);
}

// uses-cert: stamp GOLD DA2E-DFE1-ECCC-08A2
TEST(LowBatteryTracker, WarnsOnTheChargeAlone)
{
    Fed fed;
    fed.debounce(power_test::kLowCharge);
    EXPECT_EQ(fed.state, BatteryState::Low);
}

// uses-cert: stamp GOLD 4E75-ED04-D989-3124
TEST(LowBatteryTracker, DoesNotWarnAtTheVoltageItself)
{
    Fed fed;
    fed.debounce(power_test::kAtWarnVoltage);
    EXPECT_EQ(fed.state, BatteryState::Normal);
}

// uses-cert: stamp GOLD FD5C-FC72-1B93-6999
TEST(LowBatteryTracker, IsCriticalOnTheVoltageOrTheCharge)
{
    Fed onVoltage;
    Fed onCharge;
    onVoltage.debounce(power_test::kCutVoltage);
    onCharge.debounce(power_test::kCutCharge);
    EXPECT_EQ(onVoltage.state, BatteryState::Critical);
    EXPECT_EQ(onCharge.state, BatteryState::Critical);
}

// uses-cert: stamp GOLD F51D-BFB5-7F9E-F947
TEST(LowBatteryTracker, ForgetsADipOfTwentyNineSeconds)
{
    Fed fed;
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    fed.run(power_test::kFull, 1);
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    EXPECT_EQ(fed.state, BatteryState::Normal);
}

// uses-cert: stamp GOLD 81C6-050C-2494-B79C
TEST(LowBatteryTracker, ClearsOnlyBeyondTheMargins)
{
    Fed fed;
    fed.debounce(power_test::kCutVoltage);
    fed.run(power_test::kInsideVoltageMargin, 1);
    EXPECT_EQ(fed.state, BatteryState::Critical);
    fed.run(power_test::kInsideChargeMargin, 1);
    EXPECT_EQ(fed.state, BatteryState::Critical);
    fed.run(power_test::kClearing, 1);
    EXPECT_EQ(fed.state, BatteryState::Normal);
}

// uses-cert: stamp GOLD ABD8-405E-42AC-2D05
TEST(LowBatteryTracker, IsUnknownWithoutAReadingAndRestartsTheDebounce)
{
    Fed fed;
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    fed.tracker.interrupt();
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    EXPECT_EQ(fed.state, BatteryState::Normal);
}

// uses-cert: stamp GOLD 7231-9703-5117-1B69
TEST(LowBatteryTracker, RemembersTheLevelAcrossAFailedReading)
{
    Fed fed;
    fed.debounce(power_test::kCutVoltage);
    fed.tracker.interrupt();
    fed.run(power_test::kInsideVoltageMargin, 1);
    EXPECT_EQ(fed.state, BatteryState::Critical);
}

// uses-cert: stamp GOLD ED13-040B-0BEA-240B
TEST(BatteryWatch, CountsOnlyACellWithoutInput)
{
    power::BatteryWatch watch;
    const auto absent = statusOf(power::VbusPresence::Absent);
    core::Instant<core::ms> now = power_test::kStart;
    EXPECT_EQ(watch.observe(absent, now), BatteryState::Normal);
    now = now + power::kBatteryHold;
    EXPECT_EQ(watch.observe(absent, now), BatteryState::Critical);
    EXPECT_EQ(watch.observe(statusOf(power::VbusPresence::Present), now),
              BatteryState::Normal);
    EXPECT_EQ(watch.observe(absent, now), BatteryState::Normal);
}

// uses-cert: stamp GOLD 8EB6-E0E4-9265-4E78
TEST(BatteryWatch, IsUnknownWithoutTheInputOrTheLevel)
{
    power::BatteryWatch watch;
    EXPECT_EQ(watch.observe(statusOf(std::nullopt), power_test::kStart),
              BatteryState::Unknown);
    EXPECT_EQ(watch.observe({}, power_test::kStart), BatteryState::Unknown);
    auto noGauge = statusOf(power::VbusPresence::Absent);
    noGauge.level.reset();
    EXPECT_EQ(watch.observe(noGauge, power_test::kStart),
              BatteryState::Unknown);
}
