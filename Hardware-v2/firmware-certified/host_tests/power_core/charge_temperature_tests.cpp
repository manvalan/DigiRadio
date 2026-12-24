// uses-cert: stamp-file GOLD 671D-360B-4E9D-BC27
/// @file
/// Host tests of the temperature rule of the charge.

#include <gtest/gtest.h>

#include "battery_management_test_constants.hpp"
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

// uses-cert: stamp GOLD A43F-B012-29D3-7ADF
TEST(ChargeTemperatureRule, NoReadingHoldsNothing)
{
    EXPECT_EQ(power::ChargeTemperatureRule{}.verdict(),
              TemperatureVerdict::Unknown);
    EXPECT_EQ(after({power_test::kAboveHotStop, std::nullopt}),
              TemperatureVerdict::Unknown);
}

// uses-cert: stamp GOLD ECB1-ECAD-B8E7-9C8F
TEST(ChargeTemperatureRule, ARoomTemperatureAllows)
{
    EXPECT_EQ(after({power_test::kWarmRoomDie}), TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD EDB1-BC09-5C28-60BD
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
