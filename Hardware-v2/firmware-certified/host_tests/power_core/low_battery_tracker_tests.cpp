// uses-cert: stamp-file GOLD 0108-524A-38C3-7BD5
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
// uses-cert: stamp GOLD DF2D-FF3B-F8EA-94F9
struct Fed {
    /// Feeds the sample for the seconds and keeps the last answer.
    // uses-cert: stamp GOLD D882-E9ED-2005-98BB
    void run(const BatterySample& sample, int seconds)
    {
        for (int second = 0; second < seconds; ++second) {
            tracker.observe(sample, now);
            state = tracker.level();
            now = now + kOneSecond;
        }
    }

    /// Feeds the sample for a whole debounce.
    // uses-cert: stamp GOLD 4383-053B-662A-CA17
    void debounce(const BatterySample& sample)
    {
        run(sample, power_test::kSecondsBefore + 1);
    }

    power::LowBatteryTracker tracker;
    core::Instant<core::ms> now{power_test::kStart};
    BatteryState state{BatteryState::Unknown};
};

/// A status of a cell on the battery alone, with its gauge read.
// uses-cert: stamp GOLD 02C9-E2A0-0149-9DFD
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

// uses-cert: stamp GOLD 8F7D-7FFC-985F-67F5
TEST(LowBatteryTracker, WarnsAfterThirtySecondsAndNotBefore)
{
    Fed fed;
    fed.run(power_test::kLowVoltage, power_test::kSecondsBefore);
    EXPECT_EQ(fed.state, BatteryState::Normal);
    fed.run(power_test::kLowVoltage, 1);
    EXPECT_EQ(fed.state, BatteryState::Low);
}

// uses-cert: stamp GOLD C70B-6C0B-CB6E-6E1F
TEST(LowBatteryTracker, WarnsOnTheChargeAlone)
{
    Fed fed;
    fed.debounce(power_test::kLowCharge);
    EXPECT_EQ(fed.state, BatteryState::Low);
}

// uses-cert: stamp GOLD B0FD-791F-7653-1B09
TEST(LowBatteryTracker, DoesNotWarnAtTheVoltageItself)
{
    Fed fed;
    fed.debounce(power_test::kAtWarnVoltage);
    EXPECT_EQ(fed.state, BatteryState::Normal);
}

// uses-cert: stamp GOLD F3A5-C23A-87B2-4138
TEST(LowBatteryTracker, IsCriticalOnTheVoltageOrTheCharge)
{
    Fed onVoltage;
    Fed onCharge;
    onVoltage.debounce(power_test::kCutVoltage);
    onCharge.debounce(power_test::kCutCharge);
    EXPECT_EQ(onVoltage.state, BatteryState::Critical);
    EXPECT_EQ(onCharge.state, BatteryState::Critical);
}

// uses-cert: stamp GOLD 1D46-93AB-C531-080D
TEST(LowBatteryTracker, ForgetsADipOfTwentyNineSeconds)
{
    Fed fed;
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    fed.run(power_test::kFull, 1);
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    EXPECT_EQ(fed.state, BatteryState::Normal);
}

// uses-cert: stamp GOLD 1281-6406-8137-00BE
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

// uses-cert: stamp GOLD 358A-3FD2-B7B5-47DC
TEST(LowBatteryTracker, IsUnknownWithoutAReadingAndRestartsTheDebounce)
{
    Fed fed;
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    fed.tracker.interrupt();
    fed.run(power_test::kCutVoltage, power_test::kSecondsShort);
    EXPECT_EQ(fed.state, BatteryState::Normal);
}

// uses-cert: stamp GOLD 9D6F-F50F-0691-76BC
TEST(LowBatteryTracker, RemembersTheLevelAcrossAFailedReading)
{
    Fed fed;
    fed.debounce(power_test::kCutVoltage);
    fed.tracker.interrupt();
    fed.run(power_test::kInsideVoltageMargin, 1);
    EXPECT_EQ(fed.state, BatteryState::Critical);
}

// uses-cert: stamp GOLD 1DD9-94E0-6144-5671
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

// uses-cert: stamp GOLD 7DDF-A66D-CA86-C119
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
