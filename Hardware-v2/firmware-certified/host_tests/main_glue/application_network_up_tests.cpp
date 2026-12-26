// uses-cert: stamp-file GOLD 40A0-2AB6-9AEB-5245
/// @file
/// Host tests of the application over the real starter: the application
/// server comes up with a network that was retried.

#include <cstddef>

#include <gtest/gtest.h>

#include "../instant_at.hpp"
#include "application_fixtures.hpp"
#include "network_up_fixtures.hpp"

namespace {

using boot::AppServerStatus;
using boot::NetworkStackStatus;
using test_time::at;
using up_test::ServerHealth;

/// Instant of the first retry, the failure being seen at the first tick.
constexpr core::Delay<core::ms> kFirstRetry =
    boot_test::kFailureSeenMs + boot_test::kRetryDueMs;

/// A confirmed board whose application reaches the real starter.
// uses-cert: stamp GOLD 64EC-716E-7013-3B71
class ApplicationNetworkTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD C3AF-656B-58B5-4D9C
    ApplicationNetworkTest()
    {
        conditions_.image.setState(boot::BootImageState::Valid);
    }

    /// Application over the board, with the starter in place of the fake.
    // uses-cert: stamp GOLD 76F1-4559-8B2F-95DC
    boot::Application upApplication()
    {
        boot::Services board = services();
        return boot::Application(boot::Services{
            board.guard, board.recovery,
            {network_.stack, network_.credentials, network_.wifi,
             network_.http, network_.presence, network_.stackStatus,
             rig_.starter},
            board.health, board.selfTest, board.conditions, board.waysIn});
    }

    /// Runs the start order, hands the server over and ticks once.
    // uses-cert: stamp GOLD 2285-7090-5237-577E
    void boot(boot::Application& app)
    {
        static_cast<void>(app.startOrder());
        rig_.starter.serveApp({rig_.server, network_.stackStatus});
        static_cast<void>(app.confirmTick(at(boot_test::kFailureSeenMs)));
    }

    /// Nothing asked for the safe image nor for a restart.
    // uses-cert: stamp GOLD D483-899D-5AEF-0807
    void expectNoSwitch()
    {
        EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
        EXPECT_EQ(log_.countOf("control.restart"), 0U);
    }

    up_test::StarterRig rig_;
};

}  // namespace

/// With the stack down at boot the server waits, then comes up with it.
// uses-cert: stamp GOLD BA93-BA0F-D644-196F
TEST_F(ApplicationNetworkTest, RetrySuccessStartsTheAppServer)
{
    network_.stack.failStart();
    auto app = upApplication();
    boot(app);
    EXPECT_EQ(rig_.server.starts(), 0U);
    EXPECT_EQ(network_.stackStatus.appServer(), AppServerStatus::Waiting);
    network_.stack.healStart();
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(rig_.server.starts(), 1U);
    EXPECT_EQ(network_.stackStatus.appServer(), AppServerStatus::Started);
}

/// A boot server that failed takes the application server with it; both
/// come up at the retry.
// uses-cert: stamp GOLD AC2A-B5A9-85DE-F036
TEST_F(ApplicationNetworkTest, BootServerRetryStartsTheAppServer)
{
    network_.http.failStart();
    rig_.server.set(ServerHealth::Broken);
    auto app = upApplication();
    boot(app);
    network_.http.healStart();
    rig_.server.set(ServerHealth::Sound);
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(rig_.server.starts(), 2U);
    EXPECT_EQ(network_.stackStatus.appServer(), AppServerStatus::Started);
}

/// A server that fails alone is retried with the same delay every time, and
/// the image stays.
// uses-cert: stamp GOLD 1F1B-804C-55CB-0751
TEST_F(ApplicationNetworkTest, AppServerFailureIsRetriedNotSwitched)
{
    rig_.server.set(ServerHealth::Broken);
    auto app = upApplication();
    boot(app);
    static_cast<void>(app.confirmTick(
        at(boot_test::kFailureSeenMs + boot_test::kJustUnderRetryMs)));
    EXPECT_EQ(rig_.server.starts(), 1U);
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(rig_.server.starts(), 2U);
    rig_.server.set(ServerHealth::Sound);
    static_cast<void>(
        app.confirmTick(at(kFirstRetry + boot_test::kFailureSeenMs)));
    static_cast<void>(app.confirmTick(at(kFirstRetry + kFirstRetry)));
    EXPECT_EQ(rig_.server.starts(), boot_test::kStartsAfterTwoRetries);
    EXPECT_EQ(network_.stackStatus.appServer(), AppServerStatus::Started);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Started);
    expectNoSwitch();
}

/// An image on trial does not leave for its application server either.
// uses-cert: stamp GOLD 41CE-CC04-A580-5C02
TEST_F(ApplicationNetworkTest, AppServerFailureOnTrialDoesNotSwitch)
{
    conditions_.image.setState(boot::BootImageState::PendingVerify);
    rig_.server.set(ServerHealth::Broken);
    auto app = upApplication();
    boot(app);
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(rig_.server.starts(), 2U);
    expectNoSwitch();
}
