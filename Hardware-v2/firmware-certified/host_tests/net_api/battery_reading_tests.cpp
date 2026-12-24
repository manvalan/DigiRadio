// uses-cert: stamp-file GOLD 777A-4F87-8F8A-902E
/// @file
/// GET /api/system/battery: the body, every omission rule and the route.
#include <gtest/gtest.h>

#include <array>
#include <string>
#include <utility>

#include "api/battery_reading_codec.hpp"
#include "api/battery_reading_endpoint.hpp"
#include "battery_reading_test_samples.hpp"
#include "endpoint_test_support.hpp"
#include "fake_battery_fitment.hpp"
#include "power_core_test_constants.hpp"

namespace {

using boot::HttpMethod;
using power::BatteryFitted;

// uses-cert: stamp GOLD 1020-1296-377F-C95E
std::string bodyOf(const power::PowerStatus& status,
                   BatteryFitted fitted = BatteryFitted::No)
{
    return api::serializeBattery({fitted, status});
}

/// The status on battery only with this byte as the present faults.
// uses-cert: stamp GOLD 2B03-71EB-20CE-B678
std::string withFaults(std::uint8_t byte)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->status.faults.present =
        power::FaultSet{power::ChargerByte{byte}};
    return bodyOf(status);
}

// uses-cert: stamp GOLD A793-0CD1-3A58-6E6F
bool holds(const std::string& body, const char* part)
{
    return body.find(part) != std::string::npos;
}

}  // namespace

// uses-cert: stamp GOLD E084-C328-392A-AEEF
TEST(BatteryReading, SendsTheValuesOfABatteryNotDeclared)
{
    EXPECT_EQ(
        bodyOf(api_test::batteryOnlyStatus()),
        R"({"fitted":false,"valid":true,"gauge":"present",)"
        R"("percent":101,"percent_x256":25984,"battery_mv":3880,)"
        R"("percent_display":100,"gauge_setup":"unknown",)"
        R"("charger_valid":true,"usb":false,"power_good":false,)"
        R"("charge":"not_charging","charge_ma":0,"vbat_mv":3884,)"
        R"("sys_mv":3904,"temp":"normal","faults":[],)"
        R"("input_type":"other"})");
}

// uses-cert: stamp GOLD 5CAB-FDA1-FD06-563E
TEST(BatteryReading, ShowsAHundredAtTheRecordedFullCharge)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.level->charge = power::StateOfCharge{power_test::kSoc45AndHalf};
    const auto full = power::FullCharge::make(
        power::StateOfCharge{power_test::kSoc91});
    EXPECT_TRUE(holds(api::serializeBattery({.fitted = BatteryFitted::Yes,
                                             .status = status,
                                             .full = full}),
                      R"("percent_display":50,)"));
    EXPECT_TRUE(holds(bodyOf(status), R"("percent_display":47,)"));
}

// uses-cert: stamp GOLD D8D6-46D1-9801-3AB2
TEST(BatteryReading, SendsTheInputVoltageWhileUsbIsThere)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading = power::ChargerReading{
        .status = {power::ChargePhase::FastCharge, power::InputPower::Good,
                   {}},
        .vbus = power::VbusPresence::Present,
        .measured = api_test::measuredOf(api_test::kVbusvMv,
                                         api_test::kIchgrMa)};
    const std::string body = bodyOf(status, BatteryFitted::Yes);
    EXPECT_TRUE(holds(body, R"("fitted":true)"));
    EXPECT_TRUE(holds(body, R"("usb":true,"power_good":true,)"
                            R"("charge":"charging","charge_ma":500,)"
                            R"("vbat_mv":3884,"sys_mv":3904,)"
                            R"("vbus_mv":5000,)"));
}

// uses-cert: stamp GOLD 5EA9-D959-E84B-0BD6
TEST(BatteryReading, SaysNothingBeforeTheFirstRound)
{
    EXPECT_EQ(bodyOf({}),
              R"({"fitted":false,"valid":false,"gauge":"unknown",)"
              R"("charger_valid":false})");
}

// uses-cert: stamp GOLD 2155-1F21-55A2-508D
TEST(BatteryReading, NamesWhyTheGaugeGivesNothing)
{
    using power::GaugeFault;
    using power::GaugePresence;
    const std::array cases{
        std::pair{GaugeFault::Absent, R"("gauge":"absent")"},
        std::pair{GaugeFault::NotAGauge, R"("gauge":"not_a_gauge")"},
        std::pair{GaugeFault::BusError, R"("gauge":"bus_error")"}};
    for (const auto& [fault, expected] : cases) {
        power::PowerStatus status;
        status.gaugeFault = fault;
        status.gauge = fault == GaugeFault::Absent ? GaugePresence::Absent
                                                   : GaugePresence::Unknown;
        EXPECT_TRUE(holds(bodyOf(status), expected)) << expected;
        EXPECT_FALSE(holds(bodyOf(status), "percent")) << expected;
        EXPECT_FALSE(holds(bodyOf(status), "battery_mv")) << expected;
    }
}

// uses-cert: stamp GOLD 967F-2985-71D4-A44E
TEST(BatteryReading, LeavesOutTheAdcWithoutAFinishedConversion)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->measured.reset();
    const std::string body = bodyOf(status);
    for (const char* key : {"charge_ma", "vbat_mv", "sys_mv", "vbus_mv"}) {
        EXPECT_FALSE(holds(body, key)) << key;
    }
    EXPECT_TRUE(holds(body, R"("charge":"not_charging","temp")"));
}

// uses-cert: stamp GOLD 6E88-97DA-9E53-0AB4
TEST(BatteryReading, LeavesOutUsbWhenVbusWasNotRead)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->vbus.reset();
    const std::string body = bodyOf(status);
    EXPECT_FALSE(holds(body, "usb"));
    EXPECT_FALSE(holds(body, "vbus_mv"));
    EXPECT_TRUE(holds(body, R"("charger_valid":true,"power_good")"));
}

// uses-cert: stamp GOLD C3CF-6717-5FEC-4DA6
TEST(BatteryReading, NamesTheChargePhases)
{
    using power::ChargePhase;
    const std::array cases{
        std::pair{ChargePhase::PreCharge, R"("charge":"precharge")"},
        std::pair{ChargePhase::Done, R"("charge":"full")"}};
    for (const auto& [phase, expected] : cases) {
        power::PowerStatus status = api_test::batteryOnlyStatus();
        status.reading->status.phase = phase;
        EXPECT_TRUE(holds(bodyOf(status), expected)) << expected;
    }
}

// uses-cert: stamp GOLD CA57-6ABA-E415-7424
TEST(BatteryReading, ListsThePresentFaults)
{
    EXPECT_TRUE(holds(
        withFaults(api_test::kEveryFaultColdByte),
        R"("temp":"cold","faults":["watchdog","boost","safety_timer",)"
        R"("battery_ovp","ntc_cold"],"input_type")"));
    EXPECT_TRUE(holds(withFaults(api_test::kInputHotByte),
                      R"("temp":"hot","faults":["input","ntc_hot"],)"));
    EXPECT_TRUE(holds(withFaults(api_test::kThermalWarmByte),
                      R"("temp":"warm","faults":["thermal","ntc_warm"],)"));
    EXPECT_TRUE(holds(withFaults(api_test::kCoolByte),
                      R"("temp":"cool","faults":["ntc_cool"],)"));
}

// uses-cert: stamp GOLD 7BBB-0825-8EC4-6E3D
TEST(BatteryReading, LeavesOutATemperatureTheDatasheetDoesNotDefine)
{
    const std::string body = withFaults(api_test::kUndefinedNtcByte);
    EXPECT_FALSE(holds(body, "temp"));
    EXPECT_TRUE(holds(body, R"("faults":[],)"));
}

// uses-cert: stamp GOLD 48ED-269F-83CF-15A7
TEST(BatteryReading, DoesNotListALatchedFault)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->status.faults.latched = power::FaultSet{
        power::ChargerByte{api_test::kEveryFaultColdByte}};
    EXPECT_TRUE(holds(bodyOf(status), R"("faults":[],)"));
}

namespace {

// uses-cert: stamp GOLD 89B3-D9C3-F2C8-20DD
struct Rig {
    // uses-cert: stamp GOLD 7FFF-F0D8-372F-E9E9
    boot::HttpResponse ask(HttpMethod method)
    {
        return endpoint.handle(api_test::requestOf(method));
    }

    power_test::FakeBatteryFitment fitment;
    power::PowerStatusCell status;
    api_test::FakeCommandGate gate;
    api::BatteryReadingEndpoint endpoint{{fitment, status, gate}};
};

}  // namespace

// uses-cert: stamp GOLD B1DC-5AD5-A58B-792E
TEST(BatteryReadingEndpoint, AnswersWithTheStoredDeclarationAndTheCell)
{
    Rig rig;
    rig.fitment.value = BatteryFitted::Yes;
    rig.status.onRound(api_test::batteryOnlyStatus(), {});
    const auto answer = rig.ask(HttpMethod::Get);
    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(answer.body,
              api::serializeBattery({.fitted = BatteryFitted::Yes,
                                     .status = api_test::batteryOnlyStatus(),
                                     .charge = power::ChargeDecision{}}));
    EXPECT_EQ(rig.gate.asked, commands::CommandId::SystemRead);
}

// uses-cert: stamp GOLD D240-CB77-A54A-08FC
TEST(BatteryReadingEndpoint, ServesGetOnly)
{
    Rig rig;
    for (const auto method :
         {HttpMethod::Post, HttpMethod::Put, HttpMethod::Delete}) {
        const auto answer = rig.ask(method);
        EXPECT_NE(answer.status, boot::HttpStatus::Ok);
        EXPECT_FALSE(rig.gate.asked.has_value());
    }
}

// uses-cert: stamp GOLD 1EF5-F38C-EB32-189C
TEST(BatteryReadingEndpoint, RefusesACommandTheGateDenies)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;
    EXPECT_EQ(rig.ask(HttpMethod::Get).status,
              api::forbiddenResponse().status);
}
