// uses-cert: stamp-file GOLD 3A7D-263B-47A6-0C3A
/// @file
/// GET /api/system/battery: the members of the battery management.

#include <gtest/gtest.h>

#include <string>

#include "api/battery_reading_codec.hpp"
#include "battery_management_test_constants.hpp"
#include "battery_reading_test_samples.hpp"

namespace {

using power::BatteryFitted;

/// True when the body holds the text.
// uses-cert: stamp GOLD B9D0-5A8A-FC9A-A758
bool holds(const std::string& body, const std::string& part)
{
    return body.find(part) != std::string::npos;
}

/// A battery-only status whose gauge the keeper configured and saw falling.
// uses-cert: stamp GOLD D2C0-69ED-6889-4913
power::PowerStatus fallingStatus()
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.level->service = {
        .setup = power::GaugeSetup::Configured,
        .flags =
            power::GaugeFlags{power::GaugeWord{api_test::kTwoAlertsStatus},
                              power::GaugeWord{api_test::kBoardConfig}},
        .rate = power::ChargeRate{api_test::kFallingSteps}};
    return status;
}

// uses-cert: stamp GOLD FB22-1AF7-2A9F-73C0
TEST(BatteryManagement, NamesTheSourceAndTheLimits)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->status.source = power::InputSource::Adapter;
    status.reading->regulation = power::ChargerRegulation{
        power::DieRegulation::Regulating, power::InputLimit::Current,
        core::Current<core::mA>{api_test::kInputCeilingMa}};
    const std::string body =
        api::serializeBattery({BatteryFitted::No, status});
    EXPECT_TRUE(holds(body, R"("input_type":"adapter","thermal_reg":true,)"
                            R"("input_limit":"current")"));
}

// uses-cert: stamp GOLD B319-9FB3-9BFA-AD60
TEST(BatteryManagement, LeavesOutTheLimitsThatWereNotRead)
{
    const std::string body = api::serializeBattery(
        {BatteryFitted::No, api_test::batteryOnlyStatus()});
    EXPECT_FALSE(holds(body, "thermal_reg"));
    EXPECT_FALSE(holds(body, "input_limit"));
    EXPECT_FALSE(holds(body, "gauge_alerts"));
    EXPECT_FALSE(holds(body, "rate_mpct_h"));
    EXPECT_FALSE(holds(body, "time_to_"));
}

// uses-cert: stamp GOLD 5F65-EE88-73C6-28C5
TEST(BatteryManagement, GivesTheGaugeServiceAndTheTimeToEmpty)
{
    const std::string body =
        api::serializeBattery({BatteryFitted::Yes, fallingStatus()});
    EXPECT_TRUE(holds(body, R"("gauge_setup":"configured",)"
                            R"("gauge_alerts":["low_voltage",)"
                            R"("charge_change"],"rate_mpct_h":-20800,)"));
    EXPECT_FALSE(holds(body, "time_to_full_s"));
    EXPECT_TRUE(holds(body, api_test::kToEmptyText));
}

// uses-cert: stamp GOLD 1969-DA7A-BCA8-0090
TEST(BatteryManagement, TellsWhyTheKeeperHoldsTheCharge)
{
    const power::ChargeDecision decision{
        .state = power::ChargeState::Off,
        .reason = power::ChargeHoldReason::Temperature,
        .battery = BatteryFitted::Yes,
        .reapplied = power::ReapplyCount{api_test::kThreeRewrites},
        .temperature = {api_test::kHotDie, power::TemperatureVerdict::TooHot}};
    const std::string body = api::serializeBattery(
        {BatteryFitted::Yes, api_test::batteryOnlyStatus(), decision});
    EXPECT_TRUE(holds(body, R"("charge_enable":"off",)"
                            R"("hold_reason":"temperature","reapplied":3,)"
                            R"("die_rule":"too_hot","die_c":66,)"
                            R"("die_cal":{"state":"absent"}})"));
}

// uses-cert: stamp GOLD A147-1B46-CC3B-50D2
TEST(BatteryManagement, SaysTheBatteryOfABoardWithoutAGaugeIsUnmanaged)
{
    const power::ChargeDecision decision{
        .state = power::ChargeState::Off,
        .reason = power::ChargeHoldReason::Unmanaged};
    const std::string body = api::serializeBattery(
        {BatteryFitted::No, api_test::batteryOnlyStatus(), decision});
    EXPECT_TRUE(holds(body, R"("charge_enable":"off",)"
                            R"("hold_reason":"unmanaged",)"));
}

// uses-cert: stamp GOLD 3927-6997-94C8-D436
TEST(BatteryManagement, WritesTheCalibrationOnlyWhenRead)
{
    const power::DieNote die{
        .reading = api_test::kHotDie,
        .verdict = power::TemperatureVerdict::TooHot,
        .calibration = power::parseDieCalibration(
            power::CalibrationWord{api_test::kDieCalTenDegrees}),
        .corrected = core::Temperature<core::ddegC>{
            core::TemperatureInterval<core::ddegC>{
                api_test::kHotDieLessTenDegreesDc}}};
    const power::ChargeDecision decision{.temperature = die};
    const std::string body = api::serializeBattery(
        {BatteryFitted::Yes, api_test::batteryOnlyStatus(), decision});
    EXPECT_TRUE(holds(body, R"("die_c":66,"die_cal":{"state":"read",)"
                            R"("word":100,"offset_dc":100,)"
                            R"("corrected_dc":560}})"));
}

// uses-cert: stamp GOLD 22B8-F00B-1B2A-6E15
TEST(BatteryManagement, WritesOnlyTheTenBitsOfTheCalibrationField)
{
    const power::DieNote die{.calibration = power::parseDieCalibration(
                                 power::CalibrationWord{
                                     api_test::kDieCalTenDegreesHighBits})};
    const power::ChargeDecision decision{.temperature = die};
    const std::string body = api::serializeBattery(
        {BatteryFitted::Yes, api_test::batteryOnlyStatus(), decision});
    EXPECT_TRUE(holds(body, R"("die_cal":{"state":"read",)"
                            R"("word":100,"offset_dc":100}})"));
}

// uses-cert: stamp GOLD 993A-6F43-9867-216A
TEST(BatteryManagement, ShowsTheWordOfAnInvalidCalibration)
{
    const power::DieNote die{.calibration = power::parseDieCalibration(
                                 power::CalibrationWord{
                                     api_test::kDieCalBeyondTheLimit})};
    const power::ChargeDecision decision{.temperature = die};
    const std::string body = api::serializeBattery(
        {BatteryFitted::Yes, api_test::batteryOnlyStatus(), decision});
    EXPECT_TRUE(holds(body, R"("die_cal":{"state":"invalid","word":511}})"));
}

}  // namespace
