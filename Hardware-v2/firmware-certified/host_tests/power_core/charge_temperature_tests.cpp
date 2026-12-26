// uses-cert: stamp-file GOLD 774C-85C1-5E4F-31B1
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
// uses-cert: stamp GOLD 9D3D-CEF8-9094-6CFA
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

// uses-cert: stamp GOLD ABBB-8938-956D-F35C
TEST(ChargeTemperatureRule, NoReadingHoldsNothing)
{
    EXPECT_EQ(power::ChargeTemperatureRule{}.verdict(),
              TemperatureVerdict::Unknown);
    EXPECT_EQ(after({std::nullopt}), TemperatureVerdict::Unknown);
}

// uses-cert: stamp GOLD A2BB-3BA1-3816-17EF
TEST(ChargeTemperatureRule, AFailedReadKeepsTheHold)
{
    EXPECT_EQ(after({power_test::kAboveHotStop, std::nullopt}),
              TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, std::nullopt,
                     power_test::kInHotBand}),
              TemperatureVerdict::TooHot);
}

// uses-cert: stamp GOLD B994-6BB6-2FBD-29A1
TEST(ChargeTemperatureRule, ARoomTemperatureAllows)
{
    EXPECT_EQ(after({power_test::kWarmRoomDie}), TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD 45DB-7EA0-2AD3-7765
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

// uses-cert: stamp GOLD 393B-3B2E-E568-A190
TEST(ChargeTemperatureRule, TheColdEdgesBelongToTheBand)
{
    EXPECT_EQ(after({power_test::kAtColdStop}), TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kBelowColdStop, power_test::kAtColdResume}),
              TemperatureVerdict::TooCold);
}

// uses-cert: stamp GOLD 61E2-245D-F996-F801
TEST(ChargeTemperatureRule, ARoomReadingOfBoardThreeAllows)
{
    EXPECT_EQ(after({power_test::kHouseDie}), TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kBelowColdStop, power_test::kHouseDie}),
              TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD 98BF-0E01-AF46-F7CF
TEST(ChargeTemperatureRule, HeatStopsAndResumesOnlyPastTheMargin)
{
    EXPECT_EQ(after({power_test::kAboveHotStop}), TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, power_test::kInHotBand}),
              TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kAboveHotStop, power_test::kBelowHotResume}),
              TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kInHotBand}), TemperatureVerdict::Allowed);
}

// uses-cert: stamp GOLD 1931-7662-D28F-D58A
TEST(ChargeTemperatureRule, TheHotEdgesBelongToTheBand)
{
    EXPECT_EQ(after({power_test::kBelowHotStop}), TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kAtHotStop}), TemperatureVerdict::Allowed);
    EXPECT_EQ(after({power_test::kAboveHotStop, power_test::kAtHotResume}),
              TemperatureVerdict::TooHot);
}

// uses-cert: stamp GOLD 6BB2-B9E8-733D-01A8
TEST(ChargeTemperatureRule, ASummerDieHoldsTheCharge)
{
    EXPECT_EQ(after({power_test::kSummerDie}), TemperatureVerdict::TooHot);
    EXPECT_EQ(after({power_test::kFormerlyAllowedHotDie}),
              TemperatureVerdict::TooHot);
}

// uses-cert: stamp GOLD CA94-43C0-37CA-52A9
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

namespace {

/// A calibration Read with the plausible limit as its offset.
// uses-cert: stamp GOLD 3BB7-602F-CAB7-40AB
power::DieCalibration largestPlausibleCalibration()
{
    return power::parseDieCalibration(
        power::CalibrationWord{power_test::kCalAtTheLimit});
}

}  // namespace

// uses-cert: stamp GOLD F5FF-BB9E-4B20-90A0
TEST(DieWatch, KeepsTheRawReadingForTheRule)
{
    power_test::FakeCoreTemperature sensor;
    power::DieWatch watch;
    watch.calibrate(largestPlausibleCalibration());
    sensor.set(power_test::kAboveHotStop);
    watch.poll(sensor, power_test::kStart);
    EXPECT_EQ(watch.note().verdict, TemperatureVerdict::TooHot);
    EXPECT_EQ(watch.note().reading, power_test::kAboveHotStop);
}

// uses-cert: stamp GOLD 4129-8CAC-FFE2-0B64
TEST(DieWatch, GivesTheCorrectedReadingBeside)
{
    power_test::FakeCoreTemperature sensor;
    power::DieWatch watch;
    const power::DieCalibration calibration = largestPlausibleCalibration();
    watch.calibrate(calibration);
    sensor.set(power_test::kAboveHotStop);
    watch.poll(sensor, power_test::kStart);
    const auto raw =
        core::convertTo<core::ddegC>(power_test::kAboveHotStop.fromOrigin());
    const power::DieNote note = watch.note();
    EXPECT_EQ(note.calibration.state, power::CalibrationState::Read);
    EXPECT_EQ(note.corrected,
              core::Temperature<core::ddegC>{raw - *calibration.offset});
}

// uses-cert: stamp GOLD D529-600A-7967-7CA2
TEST(DieWatch, GivesNoCorrectionWithoutACalibration)
{
    power_test::FakeCoreTemperature sensor;
    power::DieWatch watch;
    sensor.set(power_test::kAboveHotStop);
    watch.poll(sensor, power_test::kStart);
    EXPECT_FALSE(watch.note().corrected.has_value());
    EXPECT_EQ(watch.note().calibration.state,
              power::CalibrationState::Absent);
}
