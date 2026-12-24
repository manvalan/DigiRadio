/// @file
/// Host tests of the temperature rule of the charge.

#include <gtest/gtest.h>

#include "battery_management_test_constants.hpp"
#include "power/charge_temperature.hpp"

namespace {

using power::TemperatureVerdict;

/// The verdict after these readings, in order.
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

TEST(ChargeTemperatureRule, NoReadingHoldsNothing)
{
    EXPECT_EQ(power::ChargeTemperatureRule{}.verdict(),
              TemperatureVerdict::Unknown);
    EXPECT_EQ(after({power_test::kAboveHotStop, std::nullopt}),
              TemperatureVerdict::Unknown);
}

TEST(ChargeTemperatureRule, ARoomTemperatureAllows)
{
    EXPECT_EQ(after({power_test::kWarmRoomDie}), TemperatureVerdict::Allowed);
}

TEST(ChargeTemperatureRule, ColdStopsAndResumesOnlyPastTheMargin)
{
    EXPECT_EQ(after({power_test::kBelowColdStop}),
              TemperatureVerdict::TooCold);
    EXPECT_EQ(after({power_test::kBelowColdStop, power_test::kInColdBand}),
              TemperatureVerdict::TooCold);
    EXPECT_EQ(after({power_test::kBelowColdStop,
                     power_test::kAboveColdResume}),
              TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kInColdBand}), TemperatureVerdict::Allowed);
}

TEST(ChargeTemperatureRule, HeatStopsAndResumesOnlyPastTheMargin)
{
    EXPECT_EQ(after({power_test::kAboveHotStop}), TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, power_test::kInHotBand}),
              TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, power_test::kBelowHotResume}),
              TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kInHotBand}), TemperatureVerdict::Allowed);
}
