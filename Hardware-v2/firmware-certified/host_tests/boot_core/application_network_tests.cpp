// uses-cert: stamp-file GOLD E27B-4213-B63B-B13B
/// @file
/// Host tests of a network that does not start: a confirmed image stays and
/// retries from the failed step, an image on trial leaves as before.

#include <cstddef>

#include <gtest/gtest.h>

#include "application_fixtures.hpp"
#include "../instant_at.hpp"
#include "test_constants.hpp"

namespace {

using boot::NetworkStackStatus;
using boot::StartOutcome;
using test_time::at;

/// Instant of the first retry, the failure being seen at the first tick.
constexpr core::Delay<core::ms> kFirstRetry =
    boot_test::kFailureSeenMs + boot_test::kRetryDueMs;

/// A board whose running image is confirmed.
// uses-cert: stamp GOLD B68A-BC61-0D29-CC40
class ApplicationNetworkTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD D26E-DC8A-F4CF-5E0D
    ApplicationNetworkTest()
    {
        conditions_.image.setState(boot::BootImageState::Valid);
    }

    /// Runs the start order, then the first tick, which starts the count.
    // uses-cert: stamp GOLD 9082-88F2-46FA-32A0
    void startAndTick(boot::Application& app)
    {
        static_cast<void>(app.startOrder());
        static_cast<void>(app.confirmTick(at(boot_test::kFailureSeenMs)));
    }

    /// Nothing asked for the safe image nor for a restart.
    // uses-cert: stamp GOLD 9BDD-01F4-6F87-88EC
    void expectNoSwitch()
    {
        EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
        EXPECT_EQ(log_.countOf("control.restart"), 0U);
        EXPECT_EQ(log_.countOf(noteOfNetworkStack()), 0U);
    }

    /// The write of the note of a switch for the network stack.
    // uses-cert: stamp GOLD ED2F-594C-AF3B-DE29
    static std::string noteOfNetworkStack()
    {
        return "note.record." +
               std::to_string(static_cast<int>(
                   boot::SafeSwitchReason::NetworkStack));
    }
};

}  // namespace

/// The image stays where it is: no slot, no note, no restart.
// uses-cert: stamp GOLD 50E5-68CD-69E5-836B
TEST_F(ApplicationNetworkTest, ConfirmedStackFailureDoesNotSwitch)
{
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    expectNoSwitch();
}

/// The boot goes on, so that the BLE and the services start.
// uses-cert: stamp GOLD E6FD-7BDD-620D-901A
TEST_F(ApplicationNetworkTest, ConfirmedStackFailureReturnsContinued)
{
    network_.stack.failStart();
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, StartOutcome::Continued);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Retrying);
}

/// Even with no safe image to go to, the boot guard counts nothing.
// uses-cert: stamp GOLD 0155-8304-5D11-D075
TEST_F(ApplicationNetworkTest, ConfirmedStackFailureDoesNotCountAFailedBoot)
{
    recovery_.slots.setRunning(kSecondSlot);
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// Without the stack there is no Wi-Fi task and no server.
// uses-cert: stamp GOLD 0EFB-C7A8-188C-0A12
TEST_F(ApplicationNetworkTest, ConfirmedStackFailureDoesNotStartWifiTask)
{
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    EXPECT_EQ(log_.countOf("wifiTask.start"), 0U);
    EXPECT_EQ(log_.countOf("wifi.connect"), 0U);
    EXPECT_EQ(log_.countOf("http.start"), 0U);
}

/// Nothing is tried again before the delay is over.
// uses-cert: stamp GOLD 1DA4-6B4F-8D19-C441
TEST_F(ApplicationNetworkTest, NoRetryBeforeTheDelay)
{
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    static_cast<void>(app.confirmTick(
        at(boot_test::kFailureSeenMs + boot_test::kJustUnderRetryMs)));
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
}

/// At the delay: the stack, the station, the server, then the port.
// uses-cert: stamp GOLD B5D5-5ACE-A292-EA83
TEST_F(ApplicationNetworkTest, RetryAtDueStartsStackThenHttpThenTask)
{
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    network_.stack.healStart();
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(log_.countOf("stack.start"), 2U);
    EXPECT_LT(log_.indexOf("wifi.connect"), log_.indexOf("wifiTask.start"));
    EXPECT_LT(log_.indexOf("http.start"), log_.indexOf("wifiTask.start"));
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Started);
}

/// Once the network is up nothing is started again.
// uses-cert: stamp GOLD 6D68-CB1C-544B-A506
TEST_F(ApplicationNetworkTest, AfterSuccessNothingIsRetried)
{
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    network_.stack.healStart();
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    static_cast<void>(app.confirmTick(at(boot_test::kOneHourMs)));
    EXPECT_EQ(log_.countOf("stack.start"), 2U);
    EXPECT_EQ(log_.countOf("http.start"), 1U);
    EXPECT_EQ(log_.countOf("wifiTask.start"), 1U);
}

/// A server that failed alone is retried alone; the station is already on
/// its way.
// uses-cert: stamp GOLD 970E-0FE1-115A-09A5
TEST_F(ApplicationNetworkTest, HttpOnlyFailureRetriesOnlyHttp)
{
    network_.http.failStart();
    auto app = application();
    startAndTick(app);
    EXPECT_EQ(log_.countOf("wifiTask.start"), 1U);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Retrying);
    network_.http.healStart();
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_EQ(log_.countOf("wifi.connect"), 1U);
    EXPECT_EQ(log_.countOf("http.start"), 2U);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Started);
    expectNoSwitch();
}

/// A retry that fails is published with its count and waits twice as long.
// uses-cert: stamp GOLD 4684-B550-93C9-66DF
TEST_F(ApplicationNetworkTest, RetryFailurePublishesRetryingWithAttempts)
{
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    EXPECT_EQ(network_.stackStatus.attempts().value(), 1U);
    static_cast<void>(app.confirmTick(at(kFirstRetry)));
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Retrying);
    EXPECT_EQ(network_.stackStatus.attempts().value(), 2U);
    static_cast<void>(app.confirmTick(
        at(kFirstRetry + boot_test::kRetryWaits[1])));
    EXPECT_EQ(log_.countOf("stack.start"), boot_test::kStartsAfterTwoRetries);
}

/// Half an hour of failures: no switch, no restart, no Wi-Fi task.
// uses-cert: stamp GOLD A098-8E9D-B591-7995
TEST_F(ApplicationNetworkTest, ManyFailuresNeverLeaveTheImage)
{
    network_.stack.failStart();
    auto app = application();
    static_cast<void>(app.startOrder());
    for (std::size_t tick = 0; tick < boot_test::kHalfHourTicks; ++tick) {
        static_cast<void>(app.confirmTick(
            at(boot::kConfirmPoll * static_cast<std::int64_t>(tick))));
    }
    EXPECT_GT(log_.countOf("stack.start"), 2U);
    EXPECT_EQ(log_.countOf("wifiTask.start"), 0U);
    expectNoSwitch();
}

/// An image on trial leaves for the safe image, as before.
// uses-cert: stamp GOLD 0D5D-B8DF-A479-A9AE
TEST_F(ApplicationNetworkTest, OnTrialStackFailureStillSwitches)
{
    conditions_.image.setState(boot::BootImageState::PendingVerify);
    network_.stack.failStart();
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(log_.countOf("wifiTask.start"), 0U);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Failed);
}

/// On trial with nowhere to go nothing is retried, and the Wi-Fi task, which
/// needs the stack, does not start.
// uses-cert: stamp GOLD 96B4-AD1D-37F0-CD73
TEST_F(ApplicationNetworkTest, OnTrialWithoutSafeDoesNotStartWifiWithStackDown)
{
    conditions_.image.setState(boot::BootImageState::PendingVerify);
    recovery_.slots.setRunning(kSecondSlot);
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    static_cast<void>(app.confirmTick(at(boot_test::kOneHourMs)));
    EXPECT_EQ(log_.countOf("wifiTask.start"), 0U);
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
}

/// A healthy boot starts the Wi-Fi task once, after the server.
// uses-cert: stamp GOLD 0373-38C7-3817-013D
TEST_F(ApplicationNetworkTest, HealthyBootStartsTheTaskAfterTheServer)
{
    auto app = application();
    startAndTick(app);
    EXPECT_EQ(log_.countOf("wifiTask.start"), 1U);
    EXPECT_LT(log_.indexOf("http.start"), log_.indexOf("wifiTask.start"));
}

/// Minimal mode retries nothing and, with the stack down, starts no task.
// uses-cert: stamp GOLD 84FC-4A18-64D1-8AA0
TEST_F(ApplicationNetworkTest, RetryDoesNotRunInMinimalMode)
{
    recovery_.control.failSelect();
    guarding_.history.setLastReset(boot::ResetKind::Panic);
    guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    static_cast<void>(app.confirmTick(at(boot_test::kOneHourMs)));
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_EQ(log_.countOf("wifiTask.start.dormant"), 0U);
}

/// A netif that failed alone leaves the loop, and health says so.
// uses-cert: stamp GOLD 6482-C5AE-FE08-E764
TEST_F(ApplicationNetworkTest, StackFailureWithTheLoopUpSaysReady)
{
    network_.stack.failStart();
    auto app = application();
    startAndTick(app);
    EXPECT_EQ(network_.stackStatus.eventLoop(),
              boot::EventLoopStatus::Ready);
}

/// A loop that could not be created is told as failed, until a retry.
// uses-cert: stamp GOLD 3200-E32F-D21E-71DE
TEST_F(ApplicationNetworkTest, LoopFailureIsPublished)
{
    network_.stack.failLoop();
    auto app = application();
    startAndTick(app);
    EXPECT_EQ(network_.stackStatus.eventLoop(),
              boot::EventLoopStatus::Failed);
    expectNoSwitch();
}

/// Only a Valid image is confirmed: a state that is neither Valid nor
/// PendingVerify is taken as on trial. An undefined state and an otadata
/// that cannot be read reach the application as Other
/// (idf_boot_state_query_tests).
// uses-cert: stamp GOLD 145B-165C-BD95-6E1A
TEST_F(ApplicationNetworkTest, AnyOtherImageStateIsTakenAsOnTrial)
{
    conditions_.image.setState(boot::BootImageState::Other);
    network_.stack.failStart();
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, StartOutcome::SafeRequested);
    EXPECT_EQ(network_.stackStatus.get(), NetworkStackStatus::Failed);
}
