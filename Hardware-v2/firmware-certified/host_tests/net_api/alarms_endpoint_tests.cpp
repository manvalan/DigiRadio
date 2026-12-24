// uses-cert: stamp-file GOLD 4A22-1124-FB0F-9FDF
/// @file
/// GET and PUT /api/alarms of the release without alarms.

#include <gtest/gtest.h>

#include <array>

#include "api/alarms_endpoints.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "fake_clock_view.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;

/// A UTC instant and the answer of the GET at it.
// uses-cert: stamp GOLD FACC-D507-BC1D-AE5C
struct Reading {
    std::int64_t utc;
    const char* body;
};

/// Winter, summer and a year that has already turned in Rome.
constexpr auto kReadings = std::to_array<Reading>({
    {api_test::kWinterNoonUtc,
     R"({"time_valid":true,"local_time":"2026-12-23T13:00","alarms":[]})"},
    {api_test::kSummerMorningUtc,
     R"({"time_valid":true,"local_time":"2026-07-01T12:05","alarms":[]})"},
    {api_test::kNewYearUtc,
     R"({"time_valid":true,"local_time":"2027-01-01T00:30","alarms":[]})"},
});

constexpr char kUnknownTime[] =
    R"({"time_valid":false,"local_time":"","alarms":[]})";

/// The two endpoints over their fakes.
// uses-cert: stamp GOLD 6DDD-23AD-D1DF-BDA5
struct Rig {
    api_test::FakeClockView clock;
    api_test::FakeClock uptime;
    api_test::FakeCommandGate gate;
    api::AlarmsPlaceholderEndpoint table{clock, uptime, gate};
    api::AlarmsRefusalEndpoint replace{gate};

    // uses-cert: stamp GOLD D6DE-5A53-1C32-3DDD
    boot::HttpResponse get()
    {
        return table.handle(requestOf(HttpMethod::Get));
    }
};

}  // namespace

// uses-cert: stamp GOLD D5F6-6F34-AAFE-7D48
TEST(AlarmsPlaceholder, AValidClockGivesTheRomeMinuteAndNoAlarm)
{
    Rig rig;
    for (const Reading& reading : kReadings) {
        rig.clock.known = api_test::utcOf(reading.utc);

        const auto response = rig.get();

        EXPECT_EQ(response.status, HttpStatus::Ok);
        EXPECT_EQ(response.body, reading.body);
    }
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerRead);
}

// uses-cert: stamp GOLD 7991-DD86-591D-617F
TEST(AlarmsPlaceholder, AnUnknownTimeIsInvalidAndEmpty)
{
    Rig rig;

    EXPECT_EQ(rig.get().body, kUnknownTime);
}

// uses-cert: stamp GOLD 1B65-F68B-5DB0-83C0
TEST(AlarmsRefusal, APutIsNotAvailableAndTheTableStaysEmpty)
{
    Rig rig;

    const auto response = rig.replace.handle(
        requestOf(HttpMethod::Put, R"({"alarms":[{"enabled":true}]})"));

    EXPECT_EQ(response.status, HttpStatus::ServiceUnavailable);
    EXPECT_EQ(response.body, R"({"error":"not_available"})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::TimerWrite);
    EXPECT_EQ(rig.get().body, kUnknownTime);
}

// uses-cert: stamp GOLD 358D-E8E5-52C6-A1F1
TEST(AlarmsEndpoints, ARefusedCommandAndOtherMethodsAreTurnedAway)
{
    Rig rig;
    api_test::expectNotServed(rig.table, HttpMethod::Post);
    api_test::expectNotServed(rig.replace, HttpMethod::Delete);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(
        rig.replace.handle(requestOf(HttpMethod::Put)));
}
