// uses-cert: stamp-file GOLD 76F5-33F9-7FA3-CDF2
/// @file
/// Host tests of the starter of what comes up with the network: the Wi-Fi
/// task, then the application server, each once, and the setup access point
/// woken only when it is allowed.

#include <cstddef>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "network_up_fixtures.hpp"

namespace {

using boot::AppServerStatus;
using up_test::ServerHealth;

/// The rig, with the gate observed by its ticks.
// uses-cert: stamp GOLD D7F3-0077-962C-F570
class NetworkUpStarterTest : public ::testing::Test {
protected:
    /// Ticks the gate once: only a woken gate passes it on.
    // uses-cert: stamp GOLD 572E-E2D6-F51C-45DF
    std::size_t ticksPassed()
    {
        rig_.gate.tick(test_time::at(boot_shell_test::kTestPeriod));
        return rig_.work.ticks();
    }

    /// Hands the application server to the starter.
    // uses-cert: stamp GOLD 8562-CB0E-5ACD-88E7
    void serveApp() { rig_.starter.serveApp({rig_.server, status_}); }

    up_test::StarterRig rig_;
    boot::NetworkStackStatusCell status_;
};

}  // namespace

/// Services first, then the network: the task, then the server, once.
// uses-cert: stamp GOLD 7E99-320E-2912-3EE0
TEST_F(NetworkUpStarterTest, StartsWifiThenAppServerOnce)
{
    serveApp();
    EXPECT_EQ(rig_.server.starts(), 0U);
    EXPECT_EQ(status_.appServer(), AppServerStatus::Waiting);
    rig_.starter.start(boot::SetupAccess::Allowed);
    EXPECT_TRUE(rig_.fakes.tasks.started().has_value());
    EXPECT_EQ(rig_.server.starts(), 1U);
    EXPECT_TRUE(rig_.server.afterTask());
    EXPECT_EQ(status_.appServer(), AppServerStatus::Started);
}

/// Two calls give one start of each, and the later one wakes nothing more.
// uses-cert: stamp GOLD E315-340B-0718-0195
TEST_F(NetworkUpStarterTest, SecondCallDoesNothing)
{
    rig_.starter.start(boot::SetupAccess::Dormant);
    serveApp();
    rig_.starter.start(boot::SetupAccess::Allowed);
    EXPECT_EQ(rig_.server.starts(), 1U);
    EXPECT_EQ(ticksPassed(), 0U);
}

/// The services of a healthy boot come after the network: the server starts
/// as soon as it is handed over.
// uses-cert: stamp GOLD 5632-2F6C-B5B6-BF26
TEST_F(NetworkUpStarterTest, ServerHandedOverLaterStartsAtOnce)
{
    rig_.starter.start(boot::SetupAccess::Allowed);
    EXPECT_EQ(rig_.server.starts(), 0U);
    serveApp();
    EXPECT_EQ(rig_.server.starts(), 1U);
}

/// A server that failed is published so and started at the next call.
// uses-cert: stamp GOLD 7811-82EC-229F-D61D
TEST_F(NetworkUpStarterTest, FailedAppServerIsStartedAgain)
{
    rig_.server.set(ServerHealth::Broken);
    rig_.starter.start(boot::SetupAccess::Allowed);
    serveApp();
    EXPECT_EQ(status_.appServer(), AppServerStatus::Failed);
    rig_.server.set(ServerHealth::Sound);
    rig_.starter.start(boot::SetupAccess::Allowed);
    EXPECT_EQ(rig_.server.starts(), 2U);
    EXPECT_EQ(status_.appServer(), AppServerStatus::Started);
}

/// A server that came up at a later call is left alone by the ones after.
// uses-cert: stamp GOLD B502-285E-9BF9-7686
TEST_F(NetworkUpStarterTest, ARecoveredAppServerIsNotStartedAgain)
{
    rig_.server.set(ServerHealth::Broken);
    rig_.starter.start(boot::SetupAccess::Allowed);
    serveApp();
    rig_.server.set(ServerHealth::Sound);
    rig_.starter.start(boot::SetupAccess::Allowed);
    rig_.starter.start(boot::SetupAccess::Allowed);
    EXPECT_EQ(rig_.server.starts(), 2U);
}

/// An allowed start wakes the access point and starts the task.
// uses-cert: stamp GOLD A626-64CB-C334-3477
TEST_F(NetworkUpStarterTest, AllowedStartWakesTheGate)
{
    rig_.starter.start(boot::SetupAccess::Allowed);
    EXPECT_TRUE(rig_.fakes.tasks.started().has_value());
    EXPECT_EQ(ticksPassed(), 1U);
}

/// In minimal mode the task starts and the access point stays dormant.
// uses-cert: stamp GOLD 755C-7932-727A-D5DF
TEST_F(NetworkUpStarterTest, MinimalModeDoesNotWakeTheGate)
{
    rig_.starter.start(boot::SetupAccess::Dormant);
    EXPECT_TRUE(rig_.fakes.tasks.started().has_value());
    EXPECT_EQ(ticksPassed(), 0U);
}
