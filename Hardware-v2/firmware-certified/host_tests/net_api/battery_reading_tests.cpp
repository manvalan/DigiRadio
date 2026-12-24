// uses-cert: stamp-file GOLD 2978-F1EB-39B7-462E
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

// uses-cert: stamp GOLD 4C4D-473B-C91B-0918
std::string bodyOf(const power::PowerStatus& status,
                   BatteryFitted fitted = BatteryFitted::No)
{
    return api::serializeBattery({fitted, status});
}

/// The status on battery only with this byte as the present faults.
// uses-cert: stamp GOLD 4E7C-38E6-34A0-9B7F
std::string withFaults(std::uint8_t byte)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->status.faults.present =
        power::FaultSet{power::ChargerByte{byte}};
    return bodyOf(status);
}

// uses-cert: stamp GOLD 9A48-969C-BCF5-9DF9
bool holds(const std::string& body, const char* part)
{
    return body.find(part) != std::string::npos;
}

}  // namespace

// uses-cert: stamp GOLD 0E53-17AF-E478-92BC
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

// uses-cert: stamp GOLD C01B-1685-103F-E91B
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

// uses-cert: stamp GOLD 510E-BDFF-7527-8FF5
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

// uses-cert: stamp GOLD 6492-7852-07BC-16C2
TEST(BatteryReading, SaysNothingBeforeTheFirstRound)
{
    EXPECT_EQ(bodyOf({}),
              R"({"fitted":false,"valid":false,"gauge":"unknown",)"
              R"("charger_valid":false})");
}

// uses-cert: stamp GOLD BFAE-272B-C67A-E7A7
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

// uses-cert: stamp GOLD BD01-8548-53B5-489F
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

// uses-cert: stamp GOLD 4EFD-DA02-5760-ABD8
TEST(BatteryReading, LeavesOutUsbWhenVbusWasNotRead)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->vbus.reset();
    const std::string body = bodyOf(status);
    EXPECT_FALSE(holds(body, "usb"));
    EXPECT_FALSE(holds(body, "vbus_mv"));
    EXPECT_TRUE(holds(body, R"("charger_valid":true,"power_good")"));
}

// uses-cert: stamp GOLD 85C3-D376-9BC9-654D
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

// uses-cert: stamp GOLD 7E4F-3CE8-1821-BCF3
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

// uses-cert: stamp GOLD 7B67-90EC-8AD7-47AA
TEST(BatteryReading, LeavesOutATemperatureTheDatasheetDoesNotDefine)
{
    const std::string body = withFaults(api_test::kUndefinedNtcByte);
    EXPECT_FALSE(holds(body, "temp"));
    EXPECT_TRUE(holds(body, R"("faults":[],)"));
}

// uses-cert: stamp GOLD 0994-5722-59BD-7A00
TEST(BatteryReading, DoesNotListALatchedFault)
{
    power::PowerStatus status = api_test::batteryOnlyStatus();
    status.reading->status.faults.latched = power::FaultSet{
        power::ChargerByte{api_test::kEveryFaultColdByte}};
    EXPECT_TRUE(holds(bodyOf(status), R"("faults":[],)"));
}

namespace {

// uses-cert: stamp GOLD AE97-4C36-2476-4D2B
struct Rig {
    // uses-cert: stamp GOLD 7DF8-14AB-A4EE-31A1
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

// uses-cert: stamp GOLD 187E-9BBC-F5DE-7766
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

// uses-cert: stamp GOLD 3767-08AB-260D-F036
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

// uses-cert: stamp GOLD 1DB1-8D31-1A9D-692B
TEST(BatteryReadingEndpoint, RefusesACommandTheGateDenies)
{
    Rig rig;
    rig.gate.answer = commands::Verdict::Denied;
    EXPECT_EQ(rig.ask(HttpMethod::Get).status,
              api::forbiddenResponse().status);
}
