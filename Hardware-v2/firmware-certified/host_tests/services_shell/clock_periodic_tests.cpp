// uses-cert: stamp-file GOLD 7035-213F-44E2-957C
/// @file
/// Tests of the work of the clock in the services cycle.
#include <gtest/gtest.h>

#include <array>

#include "fake_sntp.hpp"
#include "svc/clock.hpp"
#include "svc_shell/clock_periodic.hpp"

namespace {

using namespace svc_shell_test;
using svc_shell::SntpState;

/// The network side: the SNTP source over its doubles and the stack.
// uses-cert: stamp GOLD 2BF7-A905-A9AF-072A
struct Network {
    FakeSntpApi api;
    StillClock time;
    svc_shell::SntpTimeSource sntp{api, time};
    boot::NetworkStackStatusCell stack;
};

/// The work over the network source and a real clock.
// uses-cert: stamp GOLD A0B8-E78E-F71C-78E8
struct Rig {
    Network net;
    svc::Clock clock;
    std::array<const svc::ITimeSource*, 1> sources{&net.sntp};
    svc::TimeSync sync{sources, clock};
    svc_shell::ClockPeriodic work{net.sntp, sync, net.stack};

    /// One period of the cycle.
    // uses-cert: stamp GOLD 1E55-2C25-F1DB-DC4E
    void tick() { work.tick(net.time.now()); }
};

// uses-cert: stamp GOLD 25AF-0267-6A9C-C39F
TEST(ClockPeriodic, DoesNotStartSntpWithoutTheNetworkStack)
{
    Rig rig;
    rig.net.stack.set(boot::NetworkStackStatus::Failed);
    rig.tick();
    EXPECT_EQ(rig.net.api.starts(), 0);
    EXPECT_EQ(rig.net.sntp.state(), SntpState::Stopped);
}

// uses-cert: stamp GOLD 3222-0BF9-D753-9F3F
TEST(ClockPeriodic, StartsSntpOnceWhenTheStackIsUp)
{
    Rig rig;
    rig.tick();
    rig.tick();
    EXPECT_EQ(rig.net.api.starts(), 1);
}

// uses-cert: stamp GOLD 85F4-6825-AA74-5208
TEST(ClockPeriodic, TriesAgainAfterAFailedStart)
{
    Rig rig;
    rig.net.api.refuse();
    rig.tick();
    EXPECT_EQ(rig.net.sntp.state(), SntpState::Failed);
    rig.net.api.accept();
    rig.tick();
    EXPECT_EQ(rig.net.sntp.state(), SntpState::Running);
}

// uses-cert: stamp GOLD E1B6-7E71-5F49-5DD2
TEST(ClockPeriodic, CarriesTheTimeOfTheNetworkToTheClock)
{
    Rig rig;
    rig.tick();
    EXPECT_FALSE(rig.clock.utc(rig.net.time.now()).has_value());
    const svc::UtcTime noon{core::Delay<core::s>{kWednesdayNoonUtc}};
    rig.net.api.listener()->onTime(noon);
    rig.tick();
    EXPECT_EQ(rig.clock.utc(rig.net.time.now()), noon);
}

}  // namespace
