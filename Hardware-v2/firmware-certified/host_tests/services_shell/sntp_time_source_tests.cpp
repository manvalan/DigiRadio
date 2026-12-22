// uses-cert: stamp-file GOLD 0E71-A762-C7B7-712B
/// @file
/// Tests of the source of the network time.
#include <gtest/gtest.h>

#include <thread>

#include "fake_sntp.hpp"
#include "svc_shell/sntp_settings.hpp"
#include "svc_shell/sntp_time_source.hpp"

namespace {

using namespace svc_shell_test;
using svc_shell::SntpState;

/// A source over the doubles.
// uses-cert: stamp GOLD A1B9-B60B-A24F-2FAB
struct Rig {
    FakeSntpApi api;
    StillClock clock;
    svc_shell::SntpTimeSource source{api, clock};
};

/// The UTC time of the tests.
// uses-cert: stamp GOLD C456-3D05-C893-7C1F
svc::UtcTime noon()
{
    return svc::UtcTime{core::Delay<core::s>{kWednesdayNoonUtc}};
}

// uses-cert: stamp GOLD 38CB-31DD-55B3-5152
TEST(SntpTimeSource, IsStoppedAndSilentBeforeTheStart)
{
    const Rig rig;
    EXPECT_EQ(rig.source.state(), SntpState::Stopped);
    EXPECT_FALSE(rig.source.latest().has_value());
    EXPECT_EQ(rig.source.invalidCount(), 0U);
}

// uses-cert: stamp GOLD 107A-9537-9B83-F581
TEST(SntpTimeSource, StartsTheClientOnceWithTheConfiguredServers)
{
    Rig rig;
    EXPECT_TRUE(rig.source.start().has_value());
    EXPECT_TRUE(rig.source.start().has_value());
    EXPECT_EQ(rig.source.state(), SntpState::Running);
    EXPECT_EQ(rig.api.starts(), 1);
    EXPECT_EQ(rig.api.settings(), svc_shell::defaultSntpSettings().value());
    EXPECT_EQ(rig.api.listener(), &rig.source);
}

// uses-cert: stamp GOLD 20E9-F3F4-3D1D-B51E
TEST(SntpTimeSource, IsFailedUntilAStartSucceeds)
{
    Rig rig;
    rig.api.refuse();
    EXPECT_EQ(rig.source.start().error(), svc_shell::SntpError::StartFailed);
    EXPECT_EQ(rig.source.state(), SntpState::Failed);
    rig.api.accept();
    EXPECT_TRUE(rig.source.start().has_value());
    EXPECT_EQ(rig.source.state(), SntpState::Running);
}

// uses-cert: stamp GOLD 1E62-9E80-5A34-E933
TEST(SntpTimeSource, KeepsTheTimeWithTheInstantItArrived)
{
    Rig rig;
    rig.source.onTime(noon());
    const svc::TimeSample expected{
        noon(), rig.clock.now(), svc::TimeSource::Network};
    EXPECT_EQ(rig.source.latest(), expected);
}

// uses-cert: stamp GOLD CA57-F92D-A3BC-551E
TEST(SntpTimeSource, CountsTheInvalidTimes)
{
    Rig rig;
    rig.source.onInvalidTime();
    rig.source.onInvalidTime();
    EXPECT_EQ(rig.source.invalidCount(), 2U);
    EXPECT_FALSE(rig.source.latest().has_value());
}

// uses-cert: stamp GOLD A008-5971-9E38-FC00
TEST(SntpTimeSource, IsSharedWithTheTaskOfTheClient)
{
    Rig rig;
    std::thread client([&rig] {
        for (int round = 0; round < kConcurrentRounds; ++round) {
            rig.source.onTime(noon());
            rig.source.onInvalidTime();
        }
    });
    for (int round = 0; round < kConcurrentRounds; ++round) {
        static_cast<void>(rig.source.start());
        static_cast<void>(rig.source.latest());
        static_cast<void>(rig.source.invalidCount());
    }
    client.join();
    EXPECT_EQ(rig.source.invalidCount(),
              static_cast<std::uint32_t>(kConcurrentRounds));
}

}  // namespace
