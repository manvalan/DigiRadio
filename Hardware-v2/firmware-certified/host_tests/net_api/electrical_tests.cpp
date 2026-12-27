// uses-cert: stamp-file GOLD 2F22-DBA3-E771-555F
/// @file
/// GET /api/system/electrical: the figures, what is left out and why, and
/// the pages of the history.

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "api/electrical_query.hpp"
#include "electrical_test_constants.hpp"
#include "electrical_test_support.hpp"

namespace {

using api_test::ElectricalRig;
using api_test::holds;
using boot::HttpStatus;
using power_test::onBattery;
using power_test::onUsb;

/// Two minutes on the input, then half an hour falling on battery.
// uses-cert: stamp GOLD 5F40-0F6B-B36C-53A7
void halfAnHour(ElectricalRig& rig)
{
    for (std::uint32_t minute = 0; minute <= api_test::kLastMinute;
         ++minute) {
        if (minute < api_test::kPluggedMinutes) {
            rig.round(onUsb(api_test::kStartSoc), minute);
            continue;
        }
        const auto fallen = api_test::kFallPerMinute *
            (minute - api_test::kPluggedMinutes);
        power::PowerStatus read = onBattery(
            static_cast<std::uint16_t>(api_test::kStartSoc - fallen));
        read.reading->regulation = power::ChargerRegulation{
            power::DieRegulation::Normal, power::InputLimit::None,
            power::inputCurrentLimitOf(
                power::ChargerByte{api_test::kLimitByte})};
        rig.round(read, minute);
    }
}

/// A history of rows of the longest numbers.
// uses-cert: stamp GOLD 5A8A-507D-A025-C28B
void longestHistory(ElectricalRig& rig)
{
    for (std::uint32_t at = 0; at < api_test::kPastOnePage; ++at) {
        power::PowerStatus read = onUsb(api_test::kLongestSoc);
        read.level->service.rate = power::ChargeRate{INT16_MIN};
        rig.round(read, api_test::kLateMinute / power_test::kMinuteMs + at);
    }
}

}  // namespace

// uses-cert: stamp GOLD 6477-5DC4-6763-50E2
TEST(Electrical, AnswersTheMeasuredAndTheEstimatedOnBattery)
{
    ElectricalRig rig;
    rig.samples.loads.now = {power::AnalogState::On,
                             power::ListeningState::Listening};
    halfAnHour(rig);
    const auto response = rig.get();
    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, api_test::kBatteryBody);
}

// uses-cert: stamp GOLD E275-63D2-1D6A-1A48
TEST(Electrical, SaysOnlyWhatItKnowsBeforeTheFirstRound)
{
    ElectricalRig rig;
    EXPECT_EQ(rig.get().body, api_test::kEmptyBody);
}

// uses-cert: stamp GOLD 2588-9B63-D1B4-8DA5
TEST(Electrical, GivesNoDrainOnUsbAndSaysWhy)
{
    ElectricalRig rig;
    halfAnHour(rig);
    rig.round(onUsb(api_test::kStartSoc), api_test::kLastMinute + 1);
    const std::string body = rig.get().body;
    EXPECT_FALSE(holds(body, "drain"));
    EXPECT_TRUE(holds(body, R"("no_current_sense_on_usb")"));
    EXPECT_TRUE(holds(body, R"("input":{"present":true,"voltage":)"
                            R"({"value":5000,"unit":"mV")"));
    EXPECT_TRUE(holds(body, R"("charge_current":{"value":0,"unit":"mA")"));
}

// uses-cert: stamp GOLD 7A75-B1B9-3FED-EAC7
TEST(Electrical, LeavesOutTheChargerWhenItDoesNotAnswer)
{
    ElectricalRig rig;
    power::PowerStatus read = onBattery(api_test::kStartSoc);
    read.reading.reset();
    rig.round(read, 0);
    const std::string body = rig.get().body;
    for (const char* absent : {R"("input")", R"("system")", R"("drain")",
                               R"("voltage_charger")"}) {
        EXPECT_FALSE(holds(body, absent)) << absent;
    }
    EXPECT_TRUE(holds(body, R"("voltage_gauge")"));
}

// uses-cert: stamp GOLD 00A7-A6ED-471F-1906
TEST(Electrical, NotesTheAdcThatSysMinStops)
{
    ElectricalRig rig;
    power::PowerStatus read = onBattery(api_test::kStartSoc);
    read.level->voltage = core::Voltage<core::mV>{api_test::kLowCellMv};
    read.reading->measured.reset();
    rig.round(read, 0);
    const std::string body = rig.get().body;
    EXPECT_TRUE(holds(body, R"("adc_off_below_sys_min")"));
    EXPECT_FALSE(holds(body, R"("system")"));
}

// uses-cert: stamp GOLD 9CFC-8336-E8D8-EA32
TEST(Electrical, AddsTheSeriesOnlyWhenAsked)
{
    ElectricalRig rig;
    halfAnHour(rig);
    EXPECT_FALSE(holds(rig.get("history=0").body, R"("rows")"));
    const std::string body = rig.get("history=1").body;
    EXPECT_TRUE(holds(body, R"("history":{"period_s":60,"samples":33,)"));
    EXPECT_TRUE(holds(
        body, R"("columns":["minute","percent_x256","vcell_mv",)"
              R"("rate_mpct_h","vsys_mv","vbus_mv","charge_ma","usb",)"
              R"("analog","listening"],"rows":[)"
              R"([0,12800,3800,-9984,3884,5000,0,true,false,false],)"));
    EXPECT_TRUE(holds(
        body, R"([2,12800,3800,-9984,3884,null,null,false,false,false],)"));
    EXPECT_FALSE(holds(body, R"("next")"));
}

// uses-cert: stamp GOLD 1FEA-8A08-F94D-92A7
TEST(Electrical, GivesNullForWhatASampleDidNotRead)
{
    ElectricalRig rig;
    rig.round({}, 0);
    EXPECT_TRUE(holds(
        rig.get("history=1").body,
        R"("rows":[[0,null,null,null,null,null,null,null,false,false]])"));
}

/// Without VBUS a row has no charge current, as the route has none.
// uses-cert: stamp GOLD 9155-710B-D7D3-CF9E
TEST(Electrical, GivesNoChargeCurrentInARowWithoutVbus)
{
    ElectricalRig rig;
    rig.round(onBattery(api_test::kStartSoc), 0);
    EXPECT_TRUE(holds(rig.get("history=1").body, R"(,null,null,false,)"));
}

// uses-cert: stamp GOLD 9DE1-3279-A890-077D
TEST(Electrical, PagesTheHistoryFromTheAskedMinute)
{
    ElectricalRig rig;
    for (std::uint32_t minute = 0; minute < api_test::kPastOnePage;
         ++minute) {
        rig.round(onBattery(api_test::kStartSoc), minute);
    }
    const std::string first = rig.get("history=1").body;
    EXPECT_TRUE(holds(first, R"("rows":[[0,)"));
    EXPECT_TRUE(holds(first, R"(]],"next":60}})"));
    EXPECT_FALSE(holds(first, R"([60,)"));
    const std::string second = rig.get("history=1&from=60").body;
    EXPECT_TRUE(holds(second, R"("rows":[[60,)"));
    EXPECT_TRUE(holds(second, R"([74,)"));
    EXPECT_FALSE(holds(second, R"("next")"));
}

// uses-cert: stamp GOLD 3760-3DC5-B712-B966
TEST(Electrical, KeepsAFullPageOfTheLongestRowsInsideTheLimit)
{
    ElectricalRig rig;
    rig.samples.loads.now = {power::AnalogState::On,
                             power::ListeningState::Listening};
    longestHistory(rig);
    halfAnHour(rig);
    const std::string body = rig.get("history=1").body;
    ASSERT_TRUE(holds(body, R"("next":)"));
    EXPECT_LE(body.size(), api::kElectricalResponseBytes);
    ElectricalRig battery;
    halfAnHour(battery);
    const std::size_t fixed = battery.get().body.size();
    const std::size_t rows = body.size() - rig.get().body.size();
    EXPECT_LE(fixed + rows, api::kElectricalResponseBytes);
}

/// The limit of the route is its own: it does not follow the health card.
// uses-cert: stamp GOLD B91C-9806-9054-4097
TEST(Electrical, KeepsItsOwnLimitOfTheAnswer)
{
    EXPECT_EQ(api::kElectricalResponseBytes,
              api_test::kPinnedElectricalBytes);
}

// uses-cert: stamp GOLD 1D21-3976-EE22-F058
TEST(Electrical, RefusesAQueryItCannotRead)
{
    ElectricalRig rig;
    for (const char* query :
         {"history=2", "history", "history=1&from=", "history=1&from=-1",
          "history=1&from=12x", "from=99999999999"}) {
        const auto response = rig.get(query);
        EXPECT_EQ(response.status, HttpStatus::BadRequest) << query;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"invalid_query"})");
    }
    EXPECT_EQ(rig.get("other=3&history=1").status, HttpStatus::Ok);
}

// uses-cert: stamp GOLD 6DC6-A90F-BE52-4842
TEST(Electrical, ServesOnlyGetAndAsksTheGate)
{
    ElectricalRig rig;
    api_test::expectNotServed(rig.endpoint, boot::HttpMethod::Post);
    rig.gate.answer = commands::Verdict::Denied;
    api_test::expectForbidden(rig.get());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::SystemRead);
}
