// uses-cert: stamp-file GOLD DCA3-A685-D88A-510B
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
// uses-cert: stamp GOLD 5501-67C4-8BB5-FE67
struct Rig {
    FakeSntpApi api;
    StillClock clock;
    svc_shell::SntpTimeSource source{api, clock};
};

/// The UTC time of the tests.
// uses-cert: stamp GOLD 3F05-3EDA-4112-50A6
svc::UtcTime noon()
{
    return svc::UtcTime{core::Delay<core::s>{kWednesdayNoonUtc}};
}

// uses-cert: stamp GOLD 2D66-D634-5252-067A
TEST(SntpTimeSource, IsStoppedAndSilentBeforeTheStart)
{
    const Rig rig;
    EXPECT_EQ(rig.source.state(), SntpState::Stopped);
    EXPECT_FALSE(rig.source.latest().has_value());
    EXPECT_EQ(rig.source.invalidCount(), 0U);
}

// uses-cert: stamp GOLD 27D3-874D-424F-7A14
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

// uses-cert: stamp GOLD 99C4-1187-2FDF-9462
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

// uses-cert: stamp GOLD 08E2-FE59-0938-C589
TEST(SntpTimeSource, KeepsTheTimeWithTheInstantItArrived)
{
    Rig rig;
    rig.source.onTime(noon());
    const svc::TimeSample expected{
        noon(), rig.clock.now(), svc::TimeSource::Network};
    EXPECT_EQ(rig.source.latest(), expected);
}

// uses-cert: stamp GOLD 9B24-A53C-7CAA-0E6F
TEST(SntpTimeSource, CountsTheInvalidTimes)
{
    Rig rig;
    rig.source.onInvalidTime();
    rig.source.onInvalidTime();
    EXPECT_EQ(rig.source.invalidCount(), 2U);
    EXPECT_FALSE(rig.source.latest().has_value());
}

// uses-cert: stamp GOLD 5C8C-0D62-6DAB-FB25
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
