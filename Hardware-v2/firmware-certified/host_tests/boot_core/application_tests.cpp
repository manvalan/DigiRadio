// uses-cert: stamp-file GOLD 7182-1DF6-8248-E5EA
/// @file
/// Host tests of the start order: record the boot first, read the recovery
/// button, apply the guard, connect, serve, and confirm only after the window.

#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "application_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

using test_time::at;

/// A board whose BOOT button is held for the whole window.
// uses-cert: stamp GOLD 78DC-4A6F-4D79-C5CD
class PressedBootTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD C767-CA37-38B6-2647
    PressedBootTest() : ApplicationTest(boot::ButtonLevel::Pressed) {}
};

/// The boot is recorded before anything else reads the board.
// uses-cert: stamp GOLD DAA0-2892-9573-5D5B
TEST_F(ApplicationTest, BootIsRecordedBeforeAnyOtherCall)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    ASSERT_FALSE(log_.calls().empty());
    EXPECT_EQ(log_.calls().front(), "history.lastReset");
    EXPECT_LT(log_.indexOf("history.lastReset"), log_.indexOf("button.read"));
}

/// The recovery window is sampled at every poll period, for its full length,
/// and only then does Wi-Fi and HTTP start.
// uses-cert: stamp GOLD 43EE-79CB-45ED-D5F5
TEST_F(ApplicationTest, RecoveryWindowIsSampledThenNetworkStarts)
{
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("button.read"), kWindowSamples);
    EXPECT_LT(log_.indexOf("button.read"), log_.indexOf("credentials.read"));
    EXPECT_LT(log_.indexOf("credentials.read"), log_.indexOf("wifi.connect"));
    EXPECT_LT(log_.indexOf("wifi.connect"), log_.indexOf("http.start"));
}

/// A held BOOT button selects the safe image and restarts before any network
/// start.
// uses-cert: stamp GOLD 0E76-81EB-F1A8-BA12
TEST_F(PressedBootTest, HeldButtonGoesToSafeBeforeNetwork)
{
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(log_.countOf("wifi.connect"), 0U);
    EXPECT_EQ(log_.countOf("http.start"), 0U);
}

/// The guard's decision to go to safe is applied right after the button, and
/// it stops the start the same way.
// uses-cert: stamp GOLD E13C-4DA0-2330-1850
TEST_F(ApplicationTest, GuardGoToSafeStopsTheStart)
{
    guarding_.history.setLastReset(boot::ResetKind::Panic);
    guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(log_.countOf("http.start"), 0U);
}

/// With the safe image already running, a request to go to safe boots nothing.
// uses-cert: stamp GOLD 0265-3C82-E190-E49E
TEST_F(ApplicationTest, GoToSafeWhileSafeRunsBootsNothing)
{
    recovery_.slots.setRunning(kSecondSlot);
    guarding_.history.setLastReset(boot::ResetKind::Panic);
    guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::MinimalMode);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// Without stored credentials the station does not connect, but HTTP starts
/// so that the recovery path stays reachable.
// uses-cert: stamp GOLD C8BC-3B04-3282-557D
TEST_F(ApplicationTest, MissingCredentialsStillStartsHttp)
{
    network_.credentials.setMissing();
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("wifi.connect"), 0U);
    EXPECT_EQ(log_.countOf("http.start"), 1U);
}

/// A server that cannot start leaves the board unreachable: the start asks
/// for the safe image instead of going on without HTTP.
// uses-cert: stamp GOLD 6615-33FE-2176-A1BC
TEST_F(ApplicationTest, ServerThatCannotStartGoesToSafe)
{
    network_.http.failStart();
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// With the safe image already running, a server that cannot start asks for
/// nothing: there is no other image to go to.
// uses-cert: stamp GOLD 1B6D-2E26-B0C0-F139
TEST_F(ApplicationTest, ServerThatCannotStartWhileSafeRunsBootsNothing)
{
    recovery_.slots.setRunning(kSecondSlot);
    network_.http.failStart();
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// No confirmation happens during the start order, nor before the stability
/// window; at the window a healthy board is confirmed once.
// uses-cert: stamp GOLD A2C8-442D-9A5E-0554
TEST_F(ApplicationTest, NothingIsConfirmedBeforeTheWindow)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    static_cast<void>(app.confirmTick(
        at(boot_test::kJustUnderOneHourMs)));
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    static_cast<void>(app.confirmTick(at(boot_test::kOneHourMs)));
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// Without credentials the stack is up before the server opens its socket.
// uses-cert: stamp GOLD 2328-E576-DC4C-5E17
TEST_F(ApplicationTest, MissingCredentialsStartStackBeforeHttp)
{
    network_.credentials.setMissing();
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_LT(log_.indexOf("stack.start"), log_.indexOf("http.start"));
}

/// Credentials that cannot be read leave the stack and the server as they are.
// uses-cert: stamp GOLD F655-5861-DD57-3829
TEST_F(ApplicationTest, UnreadableCredentialsStartStackBeforeHttp)
{
    network_.credentials.failWith(boot::CredError::StoreUnavailable);
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_LT(log_.indexOf("stack.start"), log_.indexOf("http.start"));
}

/// Without a stack no server starts: the board asks for the safe image.
// uses-cert: stamp GOLD 86A3-3E71-B625-74AF
TEST_F(ApplicationTest, StackThatFailsNeverStartsHttp)
{
    network_.stack.failStart();
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("http.start"), 0U);
    EXPECT_EQ(log_.countOf("wifi.connect"), 0U);
}

/// A stack that fails is published for the health card.
// uses-cert: stamp GOLD DD17-F08F-6E4C-7D09
TEST_F(ApplicationTest, StackThatFailsIsPublished)
{
    network_.stack.failStart();
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(network_.stackStatus.get(), boot::NetworkStackStatus::Failed);
}

/// A stack that starts leaves the status as it was.
// uses-cert: stamp GOLD 8CB4-3919-8F1B-FC20
TEST_F(ApplicationTest, StackThatStartsIsNotAnError)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(network_.stackStatus.get(), boot::NetworkStackStatus::Started);
}

/// With the safe image running there is nowhere to go, and still no server.
// uses-cert: stamp GOLD 23DE-6796-626C-99BB
TEST_F(ApplicationTest, StackThatFailsWhileSafeRunsNeverStartsHttp)
{
    recovery_.slots.setRunning(kSecondSlot);
    network_.stack.failStart();
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("http.start"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// With credentials the stack starts once, before the station connects.
// uses-cert: stamp GOLD 4F67-B411-8BA2-1CBC
TEST_F(ApplicationTest, StackStartsOnceBeforeTheStation)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_LT(log_.indexOf("stack.start"), log_.indexOf("wifi.connect"));
}

/// A board without credentials, whose BLE is in the given state.
// uses-cert: stamp GOLD 50B3-6DAF-A2B8-0BF8
class NoCredentialsBootTest : public ApplicationTest {
protected:
    /// Removes the credentials and shows the BLE state on the health card.
    // uses-cert: stamp GOLD 93E8-51CE-1221-E958
    void arrange(boot::BleStatus ble, boot::BleFailureCount failures = 0)
    {
        network_.credentials.setMissing();
        boot::HealthReport report = healthAt(core::Delay<core::ms>{0});
        report.radio.ble = ble;
        report.radio.bleFailuresInARow = failures;
        health_.setReport(report);
    }
};

/// The start publishes that the credentials are missing.
// uses-cert: stamp GOLD B0B3-70FB-DCA5-2168
TEST_F(NoCredentialsBootTest, MissingCredentialsArePublished)
{
    arrange(boot::BleStatus::Running);
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(network_.presence.get(), boot::CredentialPresence::Missing);
}

/// With no way in, the board leaves for safe at the delay, and only once.
// uses-cert: stamp GOLD A03B-825F-19C7-A79B
TEST_F(NoCredentialsBootTest, NoWayInLeavesForSafeOnce)
{
    arrange(boot::BleStatus::NoPassword);
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(
        at(boot::kNoCredentialsSafeDelay - core::Delay<core::ms>{1})));
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
    static_cast<void>(app.confirmTick(at(boot::kNoCredentialsSafeDelay)));
    static_cast<void>(app.confirmTick(at(boot_test::kOneHourMs)));
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// A running BLE keeps the board in this image.
// uses-cert: stamp GOLD 720A-E5E4-66C8-EFA6
TEST_F(NoCredentialsBootTest, RunningBleKeepsTheBoard)
{
    arrange(boot::BleStatus::Running);
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot::kNoCredentialsSafeDelay)));
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// Past the delay, a stack still being retried keeps the board; the third
/// failure in a row sends it to safe.
// uses-cert: stamp GOLD 5CBC-7C77-DB79-26FC
TEST_F(NoCredentialsBootTest, FailedStackLeavesOnlyAtTheThirdFailure)
{
    constexpr auto down = boot_test::kExpectedBleDownAfterFailures;
    arrange(boot::BleStatus::TransportFailed, down - 1);
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot::kNoCredentialsSafeDelay)));
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
    arrange(boot::BleStatus::TransportFailed, down);
    static_cast<void>(app.confirmTick(at(boot::kNoCredentialsSafeDelay)));
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// With the safe image running there is nowhere to go.
// uses-cert: stamp GOLD 9042-E82D-253C-23DC
TEST_F(NoCredentialsBootTest, NoSafeImageDoesNothing)
{
    arrange(boot::BleStatus::NoPassword);
    recovery_.slots.setRunning(kSecondSlot);
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot::kNoCredentialsSafeDelay)));
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// Fixture: boots of one board, each ended by a fault reset.
// uses-cert: stamp GOLD F9A5-FF2C-D8D9-42E0
class GuardStabilityTest : public ApplicationTest {
protected:
    /// Every boot of the board was started by a panic.
    // uses-cert: stamp GOLD 285C-E268-8757-50A4
    GuardStabilityTest()
    {
        guarding_.history.setLastReset(boot::ResetKind::Panic);
    }

    /// Boots and runs one confirm tick at the uptime; returns the outcome
    /// of the start.
    // uses-cert: stamp GOLD B5B7-7D7C-0D88-07C0
    boot::StartOutcome bootAndRunUntil(core::Delay<core::ms> uptime)
    {
        // The record lives in RAM: every boot starts with a new one.
        conditions_.stability.record(boot::StableWrite::Pending);
        auto app = application();
        const auto outcome = app.startOrder();
        static_cast<void>(app.confirmTick(at(uptime)));
        return outcome.value_or(boot::StartOutcome::SafeRequested);
    }
};

/// A confirmed image whose fault resets are each hours apart never leaves.
// uses-cert: stamp GOLD E03D-9F28-E409-CE73
TEST_F(GuardStabilityTest, SeparatedFaultResetsNeverGoToSafe)
{
    conditions_.image.setState(boot::BootImageState::Valid);
    for (std::size_t boot = 0; boot < boot_test::kManyBoots; ++boot) {
        EXPECT_EQ(bootAndRunUntil(boot_test::kPastStableMs),
                  boot::StartOutcome::Continued);
    }
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// Fault resets before the stable uptime still add up to the limit.
// uses-cert: stamp GOLD 8E55-5420-152A-AB37
TEST_F(GuardStabilityTest, FaultResetsInARowStillGoToSafe)
{
    for (std::size_t boot = 1; boot < boot::kMaxAbnormalResets; ++boot) {
        EXPECT_EQ(bootAndRunUntil(boot_test::kJustUnderStableMs),
                  boot::StartOutcome::Continued);
    }
    EXPECT_EQ(bootAndRunUntil(boot_test::kJustUnderStableMs),
              boot::StartOutcome::SafeRequested);
}

/// The stable uptime clears the count, with nothing confirmed.
// uses-cert: stamp GOLD 3DE8-9B93-4B81-1844
TEST_F(GuardStabilityTest, TheCountIsClearedAtTheStableUptime)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot_test::kJustUnderStableMs)));
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 1U);
    static_cast<void>(app.confirmTick(at(boot_test::kStableMs)));
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 0U);
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}
