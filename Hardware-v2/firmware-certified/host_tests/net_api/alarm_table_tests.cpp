// uses-cert: stamp-file GOLD 157B-C43B-5F4A-DBE0
/// @file
/// GET and PUT /api/alarms: the JSON of the app, its refusals and the
/// revision of the table.

#include <gtest/gtest.h>

#include <string>
#include <thread>
#include <vector>

#include "alarm_table_test_constants.hpp"
#include "api/alarm_table_codec.hpp"
#include "api/alarm_table_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_alarm_store.hpp"
#include "fake_analog_ports.hpp"
#include "fake_clock_view.hpp"
#include "fake_station_store.hpp"
#include "svc/alarm_constants.hpp"

namespace {

using namespace alarm_api_test;
using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

/// The row of the example of the contract, as a PUT sends it.
constexpr char kExampleRow[] =
    R"({"enabled":true,"action":"on","hour":7,"minute":0,"days":31,)"
    R"("source":"preset","preset":3,"url":"","volume_db":-20,)"
    R"("duration_min":0,"fade_in_s":30})";

/// The GET of the example at 06:58 on that Monday, at revision 0.
constexpr char kExampleTable[] =
    R"({"time_valid":true,"local_time":"2027-01-04T06:58","revision":0,)"
    R"("next":{"index":0,"in_min":2},"alarms":[{"enabled":true,)"
    R"("action":"on","hour":7,"minute":0,"days":31,"source":"preset",)"
    R"("preset":3,"url":"","volume_db":-20,"duration_min":0,)"
    R"("fade_in_s":30}]})";

/// The same table once a PUT has saved it.
constexpr char kExampleTableAfterPut[] =
    R"({"time_valid":true,"local_time":"2027-01-04T06:58","revision":1,)"
    R"("next":{"index":0,"in_min":2},"alarms":[{"enabled":true,)"
    R"("action":"on","hour":7,"minute":0,"days":31,"source":"preset",)"
    R"("preset":3,"url":"","volume_db":-20,"duration_min":0,)"
    R"("fade_in_s":30}]})";

/// A body of one row.
// uses-cert: stamp GOLD 87D1-FF32-BC01-DE57
std::string tableOf(const std::string& row)
{
    return R"({"alarms":[)" + row + "]}";
}

/// The FM stations of kStationKhz, in that order.
// uses-cert: stamp GOLD 3472-47A9-CE7D-3CA0
std::vector<svc::Station> stationList()
{
    std::vector<svc::Station> stations;
    for (const int khz : kStationKhz) {
        stations.push_back(*svc::Station::fm(core::Frequency<core::kHz>{khz},
                                             *svc::StationName::make("FM")));
    }
    return stations;
}

/// The alarm of the example, on the station of preset 3.
// uses-cert: stamp GOLD E1D8-7537-F32F-C5F9
svc::Alarm exampleAlarm()
{
    svc::AlarmSpec spec;
    spec.time = *svc::AlarmTime::make(kExampleHour, kExampleMinute,
                                      kExampleDays);
    spec.station = stationList()[kExamplePreset].tuneTarget();
    spec.sound = *svc::AlarmSound::make(
        kExampleVolume, core::Delay<svc::minute>{0}, kExampleFadeIn);
    return *svc::Alarm::create(spec);
}

/// The endpoint over its fakes, on that Monday at 06:58.
// uses-cert: stamp GOLD 0DF6-4A4E-8C66-BAC2
struct Rig {
    api_test::FakeAlarmStore alarms;
    api_test::FakeStationStore stations;
    api_test::FakeClockView clock;
    api_test::FakeClock uptime;
    api_test::FakeCommandGate gate;
    api::AlarmTableEndpoint endpoint{{alarms, stations, clock, uptime},
                                     gate};

    // uses-cert: stamp GOLD FC2C-0E72-73E2-3A45
    Rig()
    {
        stations.stations = stationList();
        clock.known = api_test::utcOf(kMondayMorningUtc);
    }

    /// Puts the alarm of the example in the store, as if saved before.
    // uses-cert: stamp GOLD 8EF1-E7AE-7ADE-7C6F
    void seedExample()
    {
        const std::vector<svc::Alarm> table{exampleAlarm()};
        alarms.table = *alarms.table.replaceAll(table);
    }

    // uses-cert: stamp GOLD 1B68-7F0A-91D7-9C36
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD FC7D-6CA0-80B5-34E9
    boot::HttpResponse put(const std::string& body)
    {
        return endpoint.handle(requestOf(HttpMethod::Put, body));
    }
};

/// A refusal of the route: its status and {"error":token}.
// uses-cert: stamp GOLD 721F-F1B7-36B9-6E86
void expectRefused(const boot::HttpResponse& response, HttpStatus status,
                   const std::string& token)
{
    EXPECT_EQ(response.status, status);
    EXPECT_EQ(response.body, R"({"error":")" + token + R"("})");
}

}  // namespace

// uses-cert: stamp GOLD C841-F3A6-68B4-6CE6
TEST(AlarmTableGet, TheExampleOfTheContractIsWrittenByteForByte)
{
    Rig rig;
    rig.seedExample();

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kExampleTable);
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerRead);
}

// uses-cert: stamp GOLD 165A-CC67-EC70-BA3E
TEST(AlarmTableGet, AnUnknownTimeHasNoNextAndAnEmptyLocalTime)
{
    Rig rig;
    rig.seedExample();
    rig.clock.known.reset();

    EXPECT_EQ(rig.get().body,
              R"({"time_valid":false,"local_time":"","revision":0,)"
              R"("alarms":[{"enabled":true,"action":"on","hour":7,)"
              R"("minute":0,"days":31,"source":"preset","preset":3,)"
              R"("url":"","volume_db":-20,"duration_min":0,)"
              R"("fade_in_s":30}]})");
}

// uses-cert: stamp GOLD 7EA6-A9A3-B15E-53AD
TEST(AlarmTableGet, AStationThatLeftTheListLeavesTheRowWithoutPreset)
{
    Rig rig;
    rig.seedExample();
    rig.stations.stations.pop_back();

    EXPECT_EQ(rig.get().body,
              R"({"time_valid":true,"local_time":"2027-01-04T06:58",)"
              R"("revision":0,"next":{"index":0,"in_min":2},)"
              R"("alarms":[{"enabled":true,"action":"on","hour":7,)"
              R"("minute":0,"days":31,"source":"preset","url":"",)"
              R"("volume_db":-20,"duration_min":0,"fade_in_s":30}]})");
}

// uses-cert: stamp GOLD 9B6F-764E-67F4-BD4D
TEST(AlarmTableGet, TwoStationsAlikeGiveThePositionOfTheFirst)
{
    Rig rig;
    rig.seedExample();
    rig.stations.stations.push_back(stationList()[kExamplePreset]);
    rig.stations.stations.erase(rig.stations.stations.begin());

    // The target is now at positions 2 and 3: the GET names the first.
    EXPECT_NE(rig.get().body.find(R"("preset":2,)"), std::string::npos);
}

// uses-cert: stamp GOLD 74EE-820D-06C2-9B86
TEST(AlarmTablePut, TheExampleIsSavedAndAnsweredAsTheGet)
{
    Rig rig;

    const auto response = rig.put(tableOf(kExampleRow));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kExampleTableAfterPut);
    EXPECT_EQ(rig.alarms.writes, 1U);
    ASSERT_EQ(rig.alarms.table.entries().size(), 1U);
    EXPECT_EQ(rig.alarms.table.entries()[0].alarm, exampleAlarm());
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerWrite);
}

// uses-cert: stamp GOLD 8307-2181-D940-AF75
TEST(AlarmTablePut, MissingMembersTakeTheDefaultsOfTheContract)
{
    Rig rig;

    const auto response =
        rig.put(tableOf(R"({"hour":6,"minute":30,"preset":1})"));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_NE(response.body.find(
                  R"([{"enabled":true,"action":"on","hour":6,"minute":30,)"
                  R"("days":127,"source":"preset","preset":1,"url":"",)"
                  R"("volume_db":-20,"duration_min":0,"fade_in_s":30}])"),
              std::string::npos);
}

// uses-cert: stamp GOLD 283D-7A49-F558-8C78
TEST(AlarmTablePut, AHalfDecibelVolumeIsKeptAndWrittenBack)
{
    Rig rig;

    const auto response = rig.put(tableOf(
        R"({"hour":6,"minute":0,"preset":0,"volume_db":-12.5})"));

    EXPECT_NE(response.body.find(R"("volume_db":-12.5,)"),
              std::string::npos);
}

// uses-cert: stamp GOLD 6AF9-FCEB-C77D-7D8F
TEST(AlarmTablePut, AnOffRowHasNoStationNorSound)
{
    Rig rig;

    const auto response = rig.put(tableOf(
        R"({"action":"off","hour":23,"minute":0,"source":"web",)"
        R"("preset":99,"volume_db":99})"));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_NE(response.body.find(R"("alarms":[{"enabled":true,)"
                                 R"("action":"off","hour":23,"minute":0,)"
                                 R"("days":127}]})"),
              std::string::npos);
    EXPECT_FALSE(rig.alarms.table.entries()[0].alarm.spec().station);
}

// uses-cert: stamp GOLD 5135-8AF0-EB57-6AEC
TEST(AlarmTableCodec, AnOnRowWithoutPresetHasNoStation)
{
    const auto table =
        api::AlarmTableCodec::parse(tableOf(R"({"hour":6,"minute":0})"));

    ASSERT_TRUE(table);
    ASSERT_EQ(table->rows.size(), 1U);
    EXPECT_EQ(table->rows[0].action, svc::AlarmAction::TurnOn);
    EXPECT_FALSE(table->rows[0].preset);
}

// An on row without preset is an alarm with no station: it rings the beep,
// and the GET writes it back without preset (decision of 26/12).
// uses-cert: stamp GOLD 1F57-492B-D44A-5851
TEST(AlarmTablePut, AnOnRowWithoutPresetIsSavedAsABeepAlarm)
{
    Rig rig;

    const auto response = rig.put(tableOf(R"({"hour":6,"minute":0})"));

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(rig.alarms.writes, 1U);
    EXPECT_NE(response.body.find(R"("source":"preset","url":"",)"),
              std::string::npos);
}

// A PUT that ends while the GET reads the table: the GET must not pair the
// old rows with the new revision, or the next PUT would overwrite a change
// the app never saw (review of F, B1). Old rows go with the old revision.
// uses-cert: stamp GOLD 0A1C-032F-2F07-ACAD
TEST(AlarmTableRevision, AGetNeverPairsOldRowsWithANewRevision)
{
    Rig rig;
    rig.alarms.afterSnapshot = [&rig] {
        static_cast<void>(rig.put(tableOf(R"({"hour":6,"minute":0})")));
    };

    const auto response = rig.get();

    EXPECT_NE(response.body.find(R"("revision":0,)"), std::string::npos);
    EXPECT_NE(response.body.find(R"("alarms":[])"), std::string::npos);
}

// Two PUTs of the same revision at once, over a slow save: the check of the
// revision and the save are one step, so one saves and the other is a
// conflict (test of Verifica 3 on PR 335; without the lock both save).
// uses-cert: stamp GOLD 5291-D732-169E-7959
TEST(AlarmTableRevision, TwoPutsOfTheSameRevisionSaveOnce)
{
    Rig rig;
    rig.alarms.duringSave = [] { std::this_thread::sleep_for(kSlowSave); };
    const std::string body = R"({"revision":0,"alarms":[]})";
    HttpStatus first{};
    HttpStatus second{};

    std::thread one([&] { first = rig.put(body).status; });
    std::thread two([&] { second = rig.put(body).status; });
    one.join();
    two.join();

    EXPECT_EQ(rig.alarms.writes, 1U);
    EXPECT_NE(first, second);
    EXPECT_TRUE(first == HttpStatus::Conflict
                || second == HttpStatus::Conflict);
}

// uses-cert: stamp GOLD 7CFB-0C93-9210-A6D5
TEST(AlarmTablePut, AnEmptyBodyIsRefused)
{
    Rig rig;

    expectRefused(rig.put(""), HttpStatus::BadRequest, "empty_body");
}

/// Bodies whose table the radio does not take.
// uses-cert: stamp GOLD 357C-1F02-A92B-F87B
class AlarmTableBadBody : public ::testing::TestWithParam<const char*> {};

// uses-cert: stamp GOLD 4442-2719-9826-430B
TEST_P(AlarmTableBadBody, IsInvalidAndWritesNothing)
{
    Rig rig;

    expectRefused(rig.put(GetParam()), HttpStatus::BadRequest,
                  "invalid_alarms");
    EXPECT_EQ(rig.alarms.writes, 0U);
}

INSTANTIATE_TEST_SUITE_P(
    EachRefusal, AlarmTableBadBody,
    ::testing::Values(
        R"({"alarms":[{"hour":24,"minute":0,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":60,"preset":0}]})",
        R"({"alarms":[{"minute":0,"preset":0}]})",
        R"({"alarms":[{"hour":6,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"days":0,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"days":128,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"volume_db":-60.5,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"volume_db":12.5,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"volume_db":-20.2,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"duration_min":721,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"duration_min":-1,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"fade_in_s":301,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"action":"snooze","preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"source":"dab","preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"enabled":"yes","preset":0}]})",
        R"({"alarms":[{"hour":"6","minute":0,"preset":0}]})",
        R"({"alarms":[{"hour":6,"minute":0,"preset":-1}]})",
        R"({"alarms":[{"hour":6,"minute":0,"preset":4}]})",
        R"({"alarms":[{"hour":6,"minute":0,"preset":20}]})",
        R"({"alarms":[{"hour":6,"minute":0,"source":"web"}]})",
        R"({"alarms":[7]})", R"({"alarms":{}})", R"({"table":[]})",
        R"({"alarms":[],"revision":"0"})", "not json"));

// uses-cert: stamp GOLD 9C77-9A56-B04F-221C
TEST(AlarmTablePut, MoreRowsThanTheTableHoldsAreRefused)
{
    Rig rig;
    std::string rows = kExampleRow;
    for (std::size_t row = 1; row <= svc::kMaxAlarms; ++row) {
        rows += std::string(",") + kExampleRow;
    }

    expectRefused(rig.put(tableOf(rows)), HttpStatus::BadRequest,
                  "invalid_alarms");
    EXPECT_EQ(rig.alarms.writes, 0U);
}

// uses-cert: stamp GOLD 7873-3863-41B9-7A51
TEST(AlarmTablePut, AsManyRowsAsTheTableHoldsAreTaken)
{
    Rig rig;
    std::string rows = kExampleRow;
    for (std::size_t row = 1; row < svc::kMaxAlarms; ++row) {
        rows += std::string(",") + kExampleRow;
    }

    EXPECT_EQ(rig.put(tableOf(rows)).status, HttpStatus::Ok);
    EXPECT_EQ(rig.alarms.table.entries().size(), svc::kMaxAlarms);
}

// uses-cert: stamp GOLD A572-1775-3846-0DC4
TEST(AlarmTablePut, AStationListNotLoadedIsUnavailable)
{
    Rig rig;
    rig.stations.saved = svc::StationListCondition::NotLoaded;

    expectRefused(rig.put(tableOf(kExampleRow)),
                  HttpStatus::ServiceUnavailable, "stations_not_loaded");
    EXPECT_EQ(rig.alarms.writes, 0U);
}

// uses-cert: stamp GOLD AC37-E2CA-EAE0-E4F8
TEST(AlarmTablePut, AFailedSaveLeavesTheTableAndTheRevision)
{
    Rig rig;
    rig.seedExample();
    rig.alarms.failure = svc::AlarmStoreError::PersistFailed;

    expectRefused(rig.put(R"({"alarms":[]})"),
                  HttpStatus::ServiceUnavailable, "persist_failed");
    EXPECT_EQ(rig.get().body, kExampleTable);
}

// uses-cert: stamp GOLD B411-BFE6-ABFA-2A28
TEST(AlarmTableRevision, TheCurrentRevisionPassesAndGrows)
{
    Rig rig;

    const auto response =
        rig.put(R"({"revision":0,"alarms":[)" + std::string(kExampleRow) +
                "]}");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, kExampleTableAfterPut);
}

// uses-cert: stamp GOLD F579-C24B-9284-1FCD
TEST(AlarmTableRevision, AnOldRevisionIsAConflictAndWritesNothing)
{
    Rig rig;
    ASSERT_EQ(rig.put(tableOf(kExampleRow)).status, HttpStatus::Ok);

    expectRefused(rig.put(R"({"revision":0,"alarms":[]})"),
                  HttpStatus::Conflict, "alarms_changed");
    EXPECT_EQ(rig.alarms.writes, 1U);
    EXPECT_EQ(rig.get().body, kExampleTableAfterPut);
}

// uses-cert: stamp GOLD 5584-5201-F51F-1973
TEST(AlarmTableRevision, APutWithoutRevisionPassesAtAnyRevision)
{
    Rig rig;
    ASSERT_EQ(rig.put(tableOf(kExampleRow)).status, HttpStatus::Ok);

    const auto response = rig.put(R"({"alarms":[]})");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"time_valid":true,"local_time":"2027-01-04T06:58",)"
              R"("revision":2,"alarms":[]})");
    EXPECT_EQ(rig.alarms.writes, 2U);
}

// uses-cert: stamp GOLD 0D9F-91B1-7777-4461
TEST(AlarmTableGate, ARefusedCommandAndOtherMethodsAreTurnedAway)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Post);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.put(tableOf(kExampleRow)));
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerWrite);
    api_test::expectForbidden(rig.get());
    EXPECT_EQ(rig.alarms.writes, 0U);
}

namespace {

/// One row of the translation table and what the app reads of it.
// uses-cert: stamp GOLD 45E7-1E50-6DCE-9A66
struct FaultAnswer {
    api::AlarmTableFault fault;
    HttpStatus status;
    const char* body;
};

/// The table of alarm_table_fault.hpp, written out again.
constexpr char kInvalid[] = R"({"error":"invalid_alarms"})";

// uses-cert: stamp GOLD 3248-FD63-1944-6A53
class AlarmTableTranslation : public ::testing::TestWithParam<FaultAnswer> {
};

}  // namespace

// uses-cert: stamp GOLD C98F-A877-A6BF-D535
TEST_P(AlarmTableTranslation, EachFaultHasItsAnswer)
{
    const auto response = api::alarmFaultResponse(GetParam().fault);

    EXPECT_EQ(response.status, GetParam().status);
    EXPECT_EQ(response.body, GetParam().body);
}

INSTANTIATE_TEST_SUITE_P(
    EachRow, AlarmTableTranslation,
    ::testing::Values(
        FaultAnswer{svc::AlarmError::BadHour, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadMinute, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadDays, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadStation, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadVolume, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadDuration, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmError::BadFadeIn, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmTableError::BadPreset, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmTableError::StationGone,
                    HttpStatus::BadRequest, kInvalid},
        FaultAnswer{svc::AlarmTableError::WebNotAvailable,
                    HttpStatus::BadRequest, kInvalid},
        FaultAnswer{svc::AlarmTableError::TooMany, HttpStatus::BadRequest,
                    kInvalid},
        FaultAnswer{svc::AlarmTableError::ListNotLoaded,
                    HttpStatus::ServiceUnavailable,
                    R"({"error":"stations_not_loaded"})"},
        FaultAnswer{api::AlarmRequestFault::EmptyBody,
                    HttpStatus::BadRequest, R"({"error":"empty_body"})"},
        FaultAnswer{api::AlarmRequestFault::Unreadable,
                    HttpStatus::BadRequest, kInvalid},
        FaultAnswer{api::AlarmRequestFault::Changed, HttpStatus::Conflict,
                    R"({"error":"alarms_changed"})"},
        FaultAnswer{api::AlarmRequestFault::PersistFailed,
                    HttpStatus::ServiceUnavailable,
                    R"({"error":"persist_failed"})"}));
