// uses-cert: stamp-file GOLD D7B9-411F-87FD-BF8C
/// @file
/// Host tests of the temperature rule of the charge.

#include <gtest/gtest.h>

#include "battery_management_test_constants.hpp"
#include "fake_core_temperature.hpp"
#include "power/power_constants.hpp"
#include "power_chapter_test_constants.hpp"
#include "power_core_test_constants.hpp"
#include "power/charge_temperature.hpp"

namespace {

using power::TemperatureVerdict;

/// The verdict after these readings, in order.
// uses-cert: stamp GOLD 57BF-D6B8-7B3F-E72D
TemperatureVerdict after(
    std::initializer_list<std::optional<power::DieTemperature>> readings)
{
    power::ChargeTemperatureRule rule;
    for (const auto& reading : readings) {
        rule.observe(reading);
    }
    return rule.verdict();
}

}  // namespace

// uses-cert: stamp GOLD FD21-9003-1E6E-31FA
TEST(ChargeTemperatureRule, NoReadingHoldsNothing)
{
    EXPECT_EQ(power::ChargeTemperatureRule{}.verdict(),
              TemperatureVerdict::Unknown);
    EXPECT_EQ(after({std::nullopt}), TemperatureVerdict::Unknown);
}

// uses-cert: stamp GOLD 0FE3-7D0D-D275-EA8F
TEST(ChargeTemperatureRule, AFailedReadKeepsTheHold)
{
    EXPECT_EQ(after({power_test::kAboveHotStop, std::nullopt}),
              TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, std::nullopt,
                     power_test::kInHotBand}),
              TemperatureVerdict::TooHot);
}

// uses-cert: stamp GOLD ECB1-ECAD-B8E7-9C8F
TEST(ChargeTemperatureRule, ARoomTemperatureAllows)
{
    EXPECT_EQ(after({power_test::kWarmRoomDie}), TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD 4E08-4712-868A-8CF6
TEST(ChargeTemperatureRule, ColdStopsAndResumesOnlyPastTheMargin)
{
    EXPECT_EQ(after({power_test::kBelowColdStop}),
              TemperatureVerdict::TooCold);
    EXPECT_EQ(after({power_test::kBelowColdStop, power_test::kInColdBand}),
              TemperatureVerdict::TooCold);
    EXPECT_EQ(after({power_test::kBelowColdStop,
                     power_test::kHighInColdBand}),
              TemperatureVerdict::TooCold);
    EXPECT_EQ(after({power_test::kBelowColdStop,
                     power_test::kAboveColdResume}),
              TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kInColdBand}), TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD AF86-6555-A090-5FFA
TEST(ChargeTemperatureRule, TheColdEdgesBelongToTheBand)
{
    EXPECT_EQ(after({power_test::kAtColdStop}), TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kBelowColdStop, power_test::kAtColdResume}),
              TemperatureVerdict::TooCold);
}

// uses-cert: stamp GOLD 560C-984F-6681-0539
TEST(ChargeTemperatureRule, ARoomReadingOfBoardThreeAllows)
{
    EXPECT_EQ(after({power_test::kHouseDie}), TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kBelowColdStop, power_test::kHouseDie}),
              TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD 0BAD-4EFF-6A16-6787
TEST(ChargeTemperatureRule, HeatStopsAndResumesOnlyPastTheMargin)
{
    EXPECT_EQ(after({power_test::kAboveHotStop}), TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, power_test::kInHotBand}),
              TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, power_test::kBelowHotResume}),
              TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kInHotBand}), TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD FA41-F0AC-65CF-4C4F
TEST(DieWatch, ReadsTheDieOnceARound)
{
    power_test::FakeCoreTemperature sensor;
    power::DieWatch watch;
    sensor.set(power_test::kAboveHotStop);
    watch.poll(sensor, power_test::kStart);
    EXPECT_EQ(watch.note().verdict, TemperatureVerdict::TooHot);
    sensor.set(power_test::kBelowHotResume);
    watch.poll(sensor, power_test::kStart + power_test::kTick);
    EXPECT_EQ(watch.note().verdict, TemperatureVerdict::TooHot);
    watch.poll(sensor, power_test::kStart + power::kPowerPoll);
    EXPECT_EQ(watch.note().verdict, TemperatureVerdict::Allowed);
    EXPECT_EQ(watch.note().reading, power_test::kBelowHotResume);
}
