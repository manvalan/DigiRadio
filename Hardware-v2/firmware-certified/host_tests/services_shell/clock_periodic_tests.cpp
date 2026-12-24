// uses-cert: stamp-file GOLD FA2D-0721-0036-5157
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
// uses-cert: stamp GOLD 2640-2C75-5AAE-5A6A
struct Network {
    FakeSntpApi api;
    StillClock time;
    svc_shell::SntpTimeSource sntp{api, time};
    boot::NetworkStackStatusCell stack;
};

/// The work over the network source and a real clock.
// uses-cert: stamp GOLD D044-B0B1-A366-1328
struct Rig {
    Network net;
    svc::Clock clock;
    std::array<const svc::ITimeSource*, 1> sources{&net.sntp};
    svc::TimeSync sync{sources, clock};
    svc_shell::ClockPeriodic work{net.sntp, sync, net.stack};

    /// One period of the cycle.
    // uses-cert: stamp GOLD 34DB-6851-709C-F9DF
    void tick() { work.tick(net.time.now()); }
};

// uses-cert: stamp GOLD A27E-634C-46D7-F0FF
TEST(ClockPeriodic, DoesNotStartSntpWithoutTheNetworkStack)
{
    Rig rig;
    rig.net.stack.set(boot::NetworkStackStatus::Failed);
    rig.tick();
    EXPECT_EQ(rig.net.api.starts(), 0);
    EXPECT_EQ(rig.net.sntp.state(), SntpState::Stopped);
}

// uses-cert: stamp GOLD A9F8-B5F0-4C80-7F91
TEST(ClockPeriodic, StartsSntpOnceWhenTheStackIsUp)
{
    Rig rig;
    rig.tick();
    rig.tick();
    EXPECT_EQ(rig.net.api.starts(), 1);
}

// uses-cert: stamp GOLD E5B7-4873-F9AD-01CD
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

// uses-cert: stamp GOLD 8628-B091-C8B1-3062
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
