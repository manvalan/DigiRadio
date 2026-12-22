// uses-cert: stamp-file GOLD FBC6-D506-1257-5106
/// @file
/// Host tests of the start order: record the boot first, read the recovery
/// button, apply the guard, connect, serve, and confirm only after the window.

#include <cstdint>
#include <optional>

#include <gtest/gtest.h>

#include "boot/application.hpp"
#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/button.hpp"
#include "boot/health_report.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "self_test_fixtures.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot, where the safe image lives.
constexpr std::uint8_t kSecondSlot = 1;

/// Samples taken during the recovery window.
constexpr std::size_t kWindowSamples =
    boot::kRecoveryWindow.value() / boot::kButtonPoll.value();

/// Health of a board that is working, with the given uptime.
// uses-cert: stamp GOLD 1523-F101-762F-6A19
boot::HealthReport healthAt(core::Delay<core::ms> uptime)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{at(uptime), true, true, false,
                                           boot::HistoryHealth::Ok};
    report.reset = boot::ResetKind::PowerOn;
    return report;
}

/// Fakes of the recovery window: the button, the wait, the slots and the
/// boot control.
// uses-cert: stamp GOLD 7B28-F467-3F60-E0CC
class RecoveryFakes {
public:
    /// Binds the fakes to the log, with a button that reads the given level.
    // uses-cert: stamp GOLD 2408-02B8-C725-70AC
    RecoveryFakes(fakes::CallLog& log, boot::ButtonLevel level)
        : button(log, level), delay(log), slots(log), control(log)
    {
    }

    /// Collaborators of the recovery window, as the application takes them.
    // uses-cert: stamp GOLD FC48-F7E0-DD2D-42AC
    [[nodiscard]] boot::RecoveryServices services()
    {
        return boot::RecoveryServices{button, delay, slots, control};
    }

    fakes::FakeButton button;
    fakes::FakeDelay delay;
    fakes::FakeSlotTable slots;
    fakes::FakeBootControl control;
};

/// Fakes of the network start: the credentials, the station and the server.
// uses-cert: stamp GOLD 6A72-7C0B-6738-6D43
class NetworkFakes {
public:
    /// Binds the fakes to the shared log.
    // uses-cert: stamp GOLD C477-C951-B03D-174C
    explicit NetworkFakes(fakes::CallLog& log)
        : stack(log), credentials(log), wifi(log), http(log)
    {
    }

    /// Collaborators of the network start, as the application takes them.
    // uses-cert: stamp GOLD 360E-BA9C-0E00-2B8E
    [[nodiscard]] boot::NetworkServices services()
    {
        return boot::NetworkServices{stack, credentials, wifi, http, presence,
                                     stackStatus};
    }

    fakes::FakeNetworkStack stack;
    fakes::FakeCredentialSource credentials;
    fakes::FakeWifi wifi;
    fakes::FakeHttpListener http;
    boot::CredentialPresenceCell presence;
    boot::NetworkStackStatusCell stackStatus;
};

}  // namespace

/// Every fake of one board, with the application built over them.
// uses-cert: stamp GOLD 9147-513B-C3EB-DAC3
class ApplicationTest : public ::testing::Test {
protected:
    /// Board whose recovery button reads the given level.
    // uses-cert: stamp GOLD 4A59-26E6-3A92-15EE
    explicit ApplicationTest(
        boot::ButtonLevel level = boot::ButtonLevel::Released)
        : recovery_(log_, level)
    {
        fakes::arrangeProductionRunningBesideSafe(recovery_.slots);
        health_.setReport(healthAt(boot_test::kOneHourMs));
        selfTest_.setReport(fixtures::passedReport());
        conditions_.arrange(at(core::Delay<core::ms>{0}));
    }

    /// Application over the board's fakes.
    // uses-cert: stamp GOLD C0D5-D62E-37B4-FC96
    boot::Application application()
    {
        return boot::Application(services());
    }

    /// Services that wire the fakes of this board.
    // uses-cert: stamp GOLD 308A-EFDA-DE38-D3BE
    boot::Services services()
    {
        return boot::Services{
            guarding_.guard, recovery_.services(), network_.services(), health_,
            selfTest_,
            conditions_.conditions()};
    }

    fakes::CallLog log_;
    fakes::FakeGuarding guarding_{log_};
    RecoveryFakes recovery_;
    NetworkFakes network_{log_};
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
    fakes::FakeConfirmation conditions_;
};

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
// uses-cert: stamp GOLD 6E37-5761-4E2C-EBD9
TEST_F(ApplicationTest, GoToSafeWhileSafeRunsBootsNothing)
{
    recovery_.slots.setRunning(kSecondSlot);
    guarding_.history.setLastReset(boot::ResetKind::Panic);
    guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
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
// uses-cert: stamp GOLD 8B91-F4FC-B342-8824
class NoCredentialsBootTest : public ApplicationTest {
protected:
    /// Removes the credentials and shows the BLE state on the health card.
    // uses-cert: stamp GOLD 3679-058B-32C0-401B
    void arrange(boot::BleStatus ble)
    {
        network_.credentials.setMissing();
        boot::HealthReport report = healthAt(core::Delay<core::ms>{0});
        report.radio.ble = ble;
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
// uses-cert: stamp GOLD 0E83-81D2-E116-4B6E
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
    // uses-cert: stamp GOLD A56C-C1E2-A9E0-10E5
    boot::StartOutcome bootAndRunUntil(core::Delay<core::ms> uptime)
    {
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
