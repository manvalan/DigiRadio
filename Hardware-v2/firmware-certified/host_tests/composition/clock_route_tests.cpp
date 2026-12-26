// uses-cert: stamp-file GOLD 15A6-EBCE-DF2D-E6B6
/// @file
/// The clock as main composes it (v0.15.0 V1): the network source, the sync
/// of the services loop and GET/POST /api/clock over the same clock. The
/// app may set the time only when no better source spoke in the last six
/// hours (condition 5 of sveglie-timer-ora.md).
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "api/clock_endpoint.hpp"
#include "endpoint_test_support.hpp"
#include "fake_analog_ports.hpp"
#include "fake_sntp.hpp"
#include "svc/clock.hpp"
#include "svc/clock_constants.hpp"
#include "svc/time_sync.hpp"
#include "svc_shell/clock_periodic.hpp"
#include "svc_shell/sntp_time_source.hpp"

namespace {

using api_test::requestOf;
using boot::HttpMethod;
using boot::HttpStatus;
using svc_shell_test::kWednesdayNoonUtc;

/// The app's POST a minute after the noon of the network.
const std::string kAppBody = R"({"utc":1798027260})";

/// The answer of a sample refused for the network.
constexpr std::string_view kBetterSource =
    R"({"status":"error","reason":"better_source"})";

/// The sources and the clock of main over their fakes, in the same order.
// uses-cert: stamp GOLD 2CD2-3583-EC17-6A91
struct Time {
    api_test::FakeClock uptime;
    svc_shell_test::FakeSntpApi api;
    svc_shell::SntpTimeSource network{api, uptime};
    std::array<const svc::ITimeSource*, 1> sources{&network};
    svc::Clock clock;
    svc::TimeSync sync{sources, clock};
    boot::NetworkStackStatusCell stack;
};

/// The clock side of main and its route over the same clock.
// uses-cert: stamp GOLD 492D-448A-8BA0-2BBA
struct Rig {
    Time time;
    svc_shell::ClockPeriodic periodic{time.network, time.sync, time.stack};
    api_test::FakeCommandGate gate;
    api::ClockEndpoint route{time.clock, time.clock, time.uptime, gate};

    /// The network answers noon and the loop steps once.
    // uses-cert: stamp GOLD 341A-D8AC-2FA6-2C7C
    void networkSaysNoon()
    {
        periodic.tick(time.uptime.now());
        const svc::UtcTime noon{core::Delay<core::s>{kWednesdayNoonUtc}};
        time.api.listener()->onTime(noon);
        periodic.tick(time.uptime.now());
    }

    /// The uptime moves on by the expiry of a source.
    // uses-cert: stamp GOLD 9BF7-B772-B10F-E3A1
    void waitTheExpiry()
    {
        time.uptime.uptimeMs += static_cast<std::uint32_t>(
            core::convertTo<core::ms>(svc::kSourceExpiry).value());
    }

    // uses-cert: stamp GOLD 8233-98C8-708E-C897
    boot::HttpResponse get()
    {
        return route.handle(requestOf(HttpMethod::Get));
    }

    // uses-cert: stamp GOLD A280-1236-086A-A145
    boot::HttpResponse post()
    {
        return route.handle(requestOf(HttpMethod::Post, kAppBody));
    }
};

}  // namespace

// uses-cert: stamp GOLD 1D93-8252-FDFF-4660
TEST(ClockRoute, BeforeAnySourceTheRouteSaysNotSynced)
{
    Rig rig;

    const auto answer = rig.get();

    EXPECT_EQ(answer.status, HttpStatus::Ok);
    EXPECT_NE(answer.body.find(R"("state":"not_synced")"), std::string::npos);
}

// uses-cert: stamp GOLD 6A08-86C8-12EE-D1C5
TEST(ClockRoute, TheTimeOfTheNetworkReachesTheRoute)
{
    Rig rig;
    rig.networkSaysNoon();

    const auto answer = rig.get();

    EXPECT_NE(answer.body.find(R"("state":"synced","source":"network")"),
              std::string::npos);
}

// uses-cert: stamp GOLD 3AE1-05FC-2CD3-AE7E
TEST(ClockRoute, WithoutABetterSourceTheAppSetsTheTime)
{
    Rig rig;

    EXPECT_EQ(rig.post().status, HttpStatus::Ok);
    EXPECT_NE(rig.get().body.find(R"("source":"app")"), std::string::npos);
}

// uses-cert: stamp GOLD 9D2F-7016-2BEA-7857
TEST(ClockRoute, TheAppIsRefusedWhileTheNetworkIsFresh)
{
    Rig rig;
    rig.networkSaysNoon();

    const auto answer = rig.post();

    EXPECT_EQ(answer.status, HttpStatus::Conflict);
    EXPECT_EQ(answer.body, kBetterSource);
    EXPECT_NE(rig.get().body.find(R"("source":"network")"), std::string::npos);
}

// uses-cert: stamp GOLD 0161-7C2C-7390-47D1
TEST(ClockRoute, SixHoursAfterTheNetworkTheAppSetsTheTime)
{
    Rig rig;
    rig.networkSaysNoon();
    rig.waitTheExpiry();

    EXPECT_EQ(rig.post().status, HttpStatus::Ok);
    EXPECT_NE(rig.get().body.find(R"("source":"app")"), std::string::npos);
}
