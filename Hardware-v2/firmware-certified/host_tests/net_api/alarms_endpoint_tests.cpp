// uses-cert: stamp-file GOLD 00CA-1F74-639A-D338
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
// uses-cert: stamp GOLD DE84-1511-6B01-C9D2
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
// uses-cert: stamp GOLD A5FF-2EC4-2222-576E
struct Rig {
    api_test::FakeClockView clock;
    api_test::FakeClock uptime;
    api_test::FakeCommandGate gate;
    api::AlarmsPlaceholderEndpoint table{clock, uptime, gate};
    api::AlarmsRefusalEndpoint replace{gate};

    // uses-cert: stamp GOLD D0D9-F1AA-EDC0-6495
    boot::HttpResponse get()
    {
        return table.handle(requestOf(HttpMethod::Get));
    }
};

}  // namespace

// uses-cert: stamp GOLD E444-E9AC-6E1A-CF09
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

// uses-cert: stamp GOLD 9D18-3B83-7B2D-20BB
TEST(AlarmsPlaceholder, AnUnknownTimeIsInvalidAndEmpty)
{
    Rig rig;

    EXPECT_EQ(rig.get().body, kUnknownTime);
}

// uses-cert: stamp GOLD B0BD-08AA-2D1A-799D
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

// uses-cert: stamp GOLD 873A-2043-8DB3-E0FF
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
