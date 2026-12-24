// uses-cert: stamp-file GOLD C835-9242-BA09-1F5E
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
// uses-cert: stamp GOLD ED90-D64E-F5F0-C194
bool holds(const std::string& body, const std::string& part)
{
    return body.find(part) != std::string::npos;
}

/// A battery-only status whose gauge the keeper configured and saw falling.
// uses-cert: stamp GOLD 7350-654C-11B6-0DA2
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

// uses-cert: stamp GOLD 095B-D8DC-5233-4744
TEST(BatteryManagement, NamesTheSourceAndTheLimits)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->status.source = power::InputSource::Adapter;
    status.reading->regulation = power::ChargerRegulation{
        power::DieRegulation::Regulating, power::InputLimit::Current};
    const std::string body =
        api::serializeBattery({BatteryFitted::No, status});
    EXPECT_TRUE(holds(body, R"("input_type":"adapter","thermal_reg":true,)"
                            R"("input_limit":"current")"));
}

// uses-cert: stamp GOLD F3A7-997A-8CCA-D2D0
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

// uses-cert: stamp GOLD 05D6-9E66-CBA9-9444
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

// uses-cert: stamp GOLD BC08-E4B3-B479-F8C3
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
                            R"("die_rule":"too_hot","die_c":66})"));
}

}  // namespace
