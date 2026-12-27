// uses-cert: stamp-file GOLD BB38-F675-9BE1-9FBE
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
// uses-cert: stamp GOLD 79EE-F4B2-F000-E00F
class PressedBootTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD 0363-E378-7972-3442
    PressedBootTest() : ApplicationTest(boot::ButtonLevel::Pressed) {}
};

/// The boot is recorded before anything else reads the board.
// uses-cert: stamp GOLD E57D-4C9D-DEB0-39D1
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
// uses-cert: stamp GOLD CECF-E914-560F-36A4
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
// uses-cert: stamp GOLD DFEB-F3A6-8B38-B8AB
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
// uses-cert: stamp GOLD 1954-6ADC-7D49-F08B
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
// uses-cert: stamp GOLD 9F21-5725-6686-0A5D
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
// uses-cert: stamp GOLD 7BEA-EAAA-38EE-72BB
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
// uses-cert: stamp GOLD A169-EF7D-B589-5319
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
// uses-cert: stamp GOLD 3C6B-03BF-9DC9-0BA0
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
// uses-cert: stamp GOLD F67B-B0B3-4DEB-9578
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
// uses-cert: stamp GOLD 402D-9AED-DF38-F005
TEST_F(ApplicationTest, MissingCredentialsStartStackBeforeHttp)
{
    network_.credentials.setMissing();
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_LT(log_.indexOf("stack.start"), log_.indexOf("http.start"));
}

/// Credentials that cannot be read leave the stack and the server as they are.
// uses-cert: stamp GOLD E6FB-0141-2D54-4A14
TEST_F(ApplicationTest, UnreadableCredentialsStartStackBeforeHttp)
{
    network_.credentials.failWith(boot::CredError::StoreUnavailable);
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_LT(log_.indexOf("stack.start"), log_.indexOf("http.start"));
}

/// Without a stack no server starts: the board asks for the safe image.
// uses-cert: stamp GOLD F4E1-5160-E2C3-35E0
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
// uses-cert: stamp GOLD EED6-09E8-9C4A-34D1
TEST_F(ApplicationTest, StackThatFailsIsPublished)
{
    network_.stack.failStart();
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(network_.stackStatus.get(), boot::NetworkStackStatus::Failed);
}

/// A stack that starts leaves the status as it was.
// uses-cert: stamp GOLD 1D9D-BC66-A4EC-B6BC
TEST_F(ApplicationTest, StackThatStartsIsNotAnError)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(network_.stackStatus.get(), boot::NetworkStackStatus::Started);
}

/// With the safe image running there is nowhere to go, and still no server.
// uses-cert: stamp GOLD 1009-962E-F896-3A81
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
// uses-cert: stamp GOLD 939F-8189-8ABD-8488
TEST_F(ApplicationTest, StackStartsOnceBeforeTheStation)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("stack.start"), 1U);
    EXPECT_LT(log_.indexOf("stack.start"), log_.indexOf("wifi.connect"));
}

/// A board without credentials, whose BLE is in the given state.
// uses-cert: stamp GOLD 17A8-CA4E-46BF-4F53
class NoCredentialsBootTest : public ApplicationTest {
protected:
    /// Removes the credentials and shows the BLE state on the health card.
    // uses-cert: stamp GOLD 4D16-6BA9-806D-1D8E
    void arrange(boot::BleStatus ble, boot::BleFailureCount failures = 0)
    {
        network_.credentials.setMissing();
        boot::HealthReport report = healthAt(core::Delay<core::ms>{0});
        report.radio.ble = ble;
        report.radio.bleFailuresInARow = failures;
        health_.setReport(report);
    }

    /// Boots and ticks once a minute, for a quarter of an hour.
    // uses-cert: stamp GOLD 1E4E-5E9B-8280-4DF0
    void runAQuarterOfAnHour()
    {
        auto app = application();
        static_cast<void>(app.startOrder());
        for (auto now = boot_test::kOneMinute;
             now <= boot_test::kQuarterOfAnHour;
             now = now + boot_test::kOneMinute) {
            static_cast<void>(app.confirmTick(at(now)));
        }
    }
};

/// The start publishes that the credentials are missing.
// uses-cert: stamp GOLD CD98-B874-92BE-13B2
TEST_F(NoCredentialsBootTest, MissingCredentialsArePublished)
{
    arrange(boot::BleStatus::Running);
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(network_.presence.get(), boot::CredentialPresence::Missing);
}

/// With a way in, the lack of a network never sends the board to safe,
/// whatever the BLE stack does.
// uses-cert: stamp GOLD A2A4-2FBB-FAEA-1B23
TEST_F(NoCredentialsBootTest, NoCredentialsNeverLeaveForSafe)
{
    arrange(boot::BleStatus::NoPassword);
    runAQuarterOfAnHour();
    arrange(boot::BleStatus::TransportFailed,
            boot_test::kManyBleFailures);
    runAQuarterOfAnHour();
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// With a way in, a network that is not there keeps the board in this image.
// uses-cert: stamp GOLD 806B-8D46-5779-13ED
TEST_F(ApplicationTest, AnUnreachableNetworkNeverLeavesForSafe)
{
    boot::HealthReport report = healthAt(boot_test::kOneMinute);
    report.snapshot.wifiConnected = false;
    health_.setReport(report);
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(app.confirmTick(at(boot_test::kQuarterOfAnHour)));
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// Fixture: boots of one board, each ended by a fault reset.
// uses-cert: stamp GOLD 45E2-35E5-2C50-C6D3
class GuardStabilityTest : public ApplicationTest {
protected:
    /// Every boot of the board was started by a panic.
    // uses-cert: stamp GOLD D3B2-EFEE-44E7-29DE
    GuardStabilityTest()
    {
        guarding_.history.setLastReset(boot::ResetKind::Panic);
    }

    /// Boots and runs one confirm tick at the uptime; returns the outcome
    /// of the start.
    // uses-cert: stamp GOLD 43D0-CD2E-44DF-6DE0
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
// uses-cert: stamp GOLD 3D74-8BA1-1AF7-B812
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
// uses-cert: stamp GOLD 5D75-6546-719E-1861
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
// uses-cert: stamp GOLD 0810-B7FC-E33D-761C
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

/// Under a Release consent the count is cleared at five minutes, so that the
/// image can confirm then.
// uses-cert: stamp GOLD EDAC-0D6A-3A21-DA25
TEST_F(GuardStabilityTest, AReleaseConsentClearsTheCountAtFiveMinutes)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(conditions_.consent.withdraw());
    static_cast<void>(
        conditions_.consent.followSite(boot::ConsentScope::Release));
    static_cast<void>(
        app.confirmTick(at(boot_test::kJustUnderReleaseStableMs)));
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 1U);
    static_cast<void>(app.confirmTick(at(boot_test::kReleaseStableMs)));
    EXPECT_EQ(guarding_.history.abnormalCount().value(), 0U);
}

/// Michele, 26/12: a released image confirms after five minutes with every
/// check passed, not after the ten of the guard.
// uses-cert: stamp GOLD B667-C998-2C0E-DA6B
TEST_F(GuardStabilityTest, AReleasedImageConfirmsAtFiveMinutes)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(conditions_.consent.withdraw());
    static_cast<void>(
        conditions_.consent.followSite(boot::ConsentScope::Release));
    core::Delay<core::ms> uptime{0};
    for (; uptime < boot_test::kReleaseStableMs;
         uptime = uptime + boot::kConfirmPoll) {
        static_cast<void>(app.confirmTick(at(uptime)));
    }
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    static_cast<void>(app.confirmTick(at(uptime)));
    static_cast<void>(app.confirmTick(at(uptime + boot::kConfirmPoll)));
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}

/// The trial of Michele keeps its hour: a consent of the Trial scope does
/// not confirm at five or ten minutes.
// uses-cert: stamp GOLD 7E18-338A-1114-2D1A
TEST_F(GuardStabilityTest, AnApprovedImageStillWaitsForTheHour)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    static_cast<void>(conditions_.consent.withdraw());
    static_cast<void>(
        conditions_.consent.followSite(boot::ConsentScope::Trial));
    for (core::Delay<core::ms> uptime{0}; uptime <= boot_test::kPastStableMs;
         uptime = uptime + boot::kConfirmPoll) {
        static_cast<void>(app.confirmTick(at(uptime)));
    }
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
}

/// A board nobody could reach: off the network and holding no way in.
// uses-cert: stamp GOLD 3706-4BAE-08A0-EFB0
class NoAccessPathTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD C9F6-AAD1-D0A8-A343
    NoAccessPathTest() { network_.waysIn.held = boot::WaysIn::None; }

    /// Boots, then ticks just before the delay and at the delay.
    // uses-cert: stamp GOLD 979F-2C1A-9453-0984
    void runPastTheDelay()
    {
        static_cast<void>(app_.startOrder());
        static_cast<void>(app_.confirmTick(
            at(boot::kNoAccessPathSafeDelay - core::Delay<core::ms>{1})));
        restartsBeforeTheDelay_ = log_.countOf("control.restart");
        static_cast<void>(app_.confirmTick(at(boot::kNoAccessPathSafeDelay)));
    }

    std::size_t restartsBeforeTheDelay_ = 0;
    boot::Application app_{services()};
};

/// Without credentials and without a way in, the board leaves for safe at the
/// delay, and only once.
// uses-cert: stamp GOLD DB58-65B2-53BB-5E9D
TEST_F(NoAccessPathTest, NoWayInLeavesForSafeOnceAtTheDelay)
{
    network_.credentials.setMissing();

    runPastTheDelay();
    static_cast<void>(app_.confirmTick(at(boot_test::kOneHourMs)));

    EXPECT_EQ(restartsBeforeTheDelay_, 0U);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// Stored credentials of a network that is not there do not save a board
/// that nobody could give another network to.
// uses-cert: stamp GOLD CA7F-2FF5-8D4A-5120
TEST_F(NoAccessPathTest, AnUnreachableNetworkAndNoWayInLeaveForSafe)
{
    runPastTheDelay();

    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// On the network the board can be reached: it stays.
// uses-cert: stamp GOLD D1C2-7DF4-7AAE-62E7
TEST_F(NoAccessPathTest, ABoardOnTheNetworkStays)
{
    network_.wifi.joinNetwork();

    runPastTheDelay();

    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// With a way in the board stays, whatever the network does.
// uses-cert: stamp GOLD 03FD-C99B-91AE-91F1
TEST_F(NoAccessPathTest, AWayInKeepsTheBoard)
{
    network_.waysIn.held = boot::WaysIn::Some;
    network_.credentials.setMissing();

    runPastTheDelay();
    static_cast<void>(app_.confirmTick(at(boot_test::kOneHourMs)));

    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// A confirmed image off the network with no way in stays in production: an
/// hour of ticks selects no slot and restarts nothing.
// uses-cert: stamp GOLD 753C-894C-2478-C9F7
TEST_F(NoAccessPathTest, AConfirmedImageStaysInProductionForAnHour)
{
    conditions_.image.setState(boot::BootImageState::Valid);
    network_.credentials.setMissing();
    static_cast<void>(app_.startOrder());

    for (core::Delay<core::ms> now{0}; now <= boot_test::kOneHourMs;
         now = now + boot_test::kOneSecondStep) {
        static_cast<void>(app_.confirmTick(at(now)));
    }

    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// With the safe image running there is nowhere to go.
// uses-cert: stamp GOLD E42D-CA60-A9F8-6B63
TEST_F(NoAccessPathTest, NoSafeImageDoesNothing)
{
    recovery_.slots.setRunning(kSecondSlot);

    runPastTheDelay();

    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}
