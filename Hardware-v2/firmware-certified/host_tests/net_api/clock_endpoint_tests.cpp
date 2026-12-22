// uses-cert: stamp-file GOLD D653-7541-B6C1-0B01
/// @file
/// GET and POST /api/clock over the view and the sink of the time.

#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/clock_endpoint.hpp"
#include "api_test_constants.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "fake_clock_view.hpp"
#include "fake_time_sink.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using svc::ClockState;
using svc::SyncRefusal;
using svc::TimeSource;

/// The endpoint over its fakes.
// uses-cert: stamp GOLD 8ABF-049A-7F8B-25E2
struct Rig {
    api_test::FakeClockView clock;
    api_test::FakeTimeSink sink;
    api_test::FakeClock uptime;
    api_test::FakeCommandGate gate;
    api::ClockEndpoint endpoint{clock, sink, uptime, gate};

    // uses-cert: stamp GOLD 578F-BE6F-6AD7-F2BC
    boot::HttpResponse get()
    {
        return endpoint.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD C7E7-D2D2-C804-80D6
    boot::HttpResponse post(const char* body)
    {
        return endpoint.handle(requestOf(HttpMethod::Post, body));
    }
};

/// A state and source and the words the GET gives them.
// uses-cert: stamp GOLD 5BC3-1114-A993-74E3
struct Words {
    ClockState state;
    TimeSource source;
    const char* text;
};

constexpr auto kWords = std::to_array<Words>({
    {ClockState::Synced, TimeSource::Network,
     R"("state":"synced","source":"network")"},
    {ClockState::Synced, TimeSource::Dab,
     R"("state":"synced","source":"dab")"},
    {ClockState::Holdover, TimeSource::App,
     R"("state":"holdover","source":"app")"},
    {ClockState::Synced, TimeSource::Retained,
     R"("state":"synced","source":"retained")"},
});

/// A refusal of the sink and the answer it gets.
// uses-cert: stamp GOLD 3288-1F26-821F-CAE7
struct Refused {
    SyncRefusal refusal;
    const char* body;
};

constexpr auto kRefused = std::to_array<Refused>({
    {SyncRefusal::BetterSourceActive,
     R"({"status":"error","reason":"better_source"})"},
    {SyncRefusal::Implausible,
     R"({"status":"error","reason":"rejected"})"},
    {SyncRefusal::Outdated, R"({"status":"error","reason":"rejected"})"},
});

/// Bodies whose utc is absent or not a time the device can hold.
constexpr auto kBadTimes = std::to_array<const char*>({
    "{}",
    R"({"utc":"now"})",
    R"({"utc":-1})",
    R"({"utc":4102444800})",
});

}  // namespace

// uses-cert: stamp GOLD BE82-52E3-E9A0-21C3
TEST(ClockEndpoint, ASyncedClockGivesUtcAndTheRomeWeekHour)
{
    Rig rig;
    rig.clock.known = api_test::utcOf(api_test::kWinterNoonUtc);
    rig.clock.said = {ClockState::Synced, TimeSource::Network,
                      api_test::kClockAge};

    const auto response = rig.get();

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body,
              R"({"state":"synced","source":"network","age_s":12,)"
              R"("utc":1798027200,)"
              R"("local":{"weekday":2,"hour":13,"minute":0}})");
    EXPECT_EQ(rig.gate.asked, commands::CommandId::ClockRead);
}

// uses-cert: stamp GOLD E88E-07AF-9947-30F9
TEST(ClockEndpoint, AnUnknownTimeIsNullInEveryMember)
{
    Rig rig;

    EXPECT_EQ(rig.get().body,
              R"({"state":"not_synced","source":null,"age_s":null,)"
              R"("utc":null,"local":null})");
    EXPECT_TRUE(rig.sink.offered.empty());
}

// uses-cert: stamp GOLD 0490-253B-AE67-75A6
TEST(ClockEndpoint, EveryStateAndSourceHasItsWord)
{
    Rig rig;
    for (const Words& words : kWords) {
        rig.clock.said = {words.state, words.source, {}};

        EXPECT_NE(rig.get().body.find(words.text), std::string::npos);
    }
}

// uses-cert: stamp GOLD 101A-3473-ADF7-ACE8
TEST(ClockEndpoint, APostOffersTheTimeOfTheAppTakenNow)
{
    Rig rig;
    rig.uptime.uptimeMs = api_test::kUptimeMs;

    const auto response = rig.post(R"({"utc":1798027200})");

    EXPECT_EQ(response.status, HttpStatus::Ok);
    EXPECT_EQ(response.body, R"({"status":"ok"})");
    const svc::TimeSample sample{
        api_test::utcOf(api_test::kWinterNoonUtc), rig.uptime.now(),
        TimeSource::App};
    EXPECT_EQ(rig.sink.offered, std::vector{sample});
    EXPECT_EQ(rig.gate.asked, commands::CommandId::ClockWrite);
}

// uses-cert: stamp GOLD 2DD8-693E-A64A-6262
TEST(ClockEndpoint, ARefusedSampleIsAConflict)
{
    Rig rig;
    for (const Refused& row : kRefused) {
        rig.sink.refusal = row.refusal;

        const auto response = rig.post(R"({"utc":1798027200})");

        EXPECT_EQ(response.status, HttpStatus::Conflict);
        EXPECT_EQ(response.body, row.body);
    }
}

// uses-cert: stamp GOLD B265-A773-7D56-64AE
TEST(ClockEndpoint, ABadBodyOffersNothing)
{
    Rig rig;
    for (const char* body : kBadTimes) {
        const auto response = rig.post(body);

        EXPECT_EQ(response.status, HttpStatus::BadRequest) << body;
        EXPECT_EQ(response.body,
                  R"({"status":"error","reason":"missing_field"})");
    }
    EXPECT_EQ(rig.post("utc").body,
              R"({"status":"error","reason":"invalid_json"})");
    EXPECT_TRUE(rig.sink.offered.empty());
}

// uses-cert: stamp GOLD 1810-292C-D9D2-52AA
TEST(ClockEndpoint, ARefusedCommandAndOtherMethodsAreTurnedAway)
{
    Rig rig;
    api_test::expectNotServed(rig.endpoint, HttpMethod::Put);
    rig.gate.answer = commands::Verdict::Denied;

    api_test::expectForbidden(rig.get());
    api_test::expectForbidden(rig.post(R"({"utc":1798027200})"));
    EXPECT_TRUE(rig.sink.offered.empty());
}
