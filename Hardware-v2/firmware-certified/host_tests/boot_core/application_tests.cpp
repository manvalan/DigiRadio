// uses-cert: stamp-file GOLD B847-9C29-7FA5-9E22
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

namespace {

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot, where the safe image lives.
constexpr std::uint8_t kSecondSlot = 1;

/// Samples taken during the recovery window.
constexpr std::size_t kWindowSamples =
    boot::kRecoveryWindowMs / boot::kButtonPollMs;

/// Health of a board that is working, with the given uptime.
// uses-cert: stamp GOLD 58F7-ED9C-5C76-4B9B
boot::HealthReport healthAt(std::uint32_t uptimeMs)
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{uptimeMs, true, true, false,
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
// uses-cert: stamp GOLD D87C-52C8-9B9D-8EBF
class NetworkFakes {
public:
    /// Binds the fakes to the shared log.
    // uses-cert: stamp GOLD B416-4D6B-BAFB-247E
    explicit NetworkFakes(fakes::CallLog& log)
        : credentials(log), wifi(log), http(log)
    {
    }

    /// Collaborators of the network start, as the application takes them.
    // uses-cert: stamp GOLD 9683-C0CC-536B-39EE
    [[nodiscard]] boot::NetworkServices services()
    {
        return boot::NetworkServices{credentials, wifi, http};
    }

    fakes::FakeCredentialSource credentials;
    fakes::FakeWifi wifi;
    fakes::FakeHttpListener http;
};

}  // namespace

/// Every fake of one board, with the application built over them.
// uses-cert: stamp GOLD 750A-5D45-6FC0-61F5
class ApplicationTest : public ::testing::Test {
protected:
    /// Board whose recovery button reads the given level.
    // uses-cert: stamp GOLD 7A0D-7794-EE0F-B3EB
    explicit ApplicationTest(
        boot::ButtonLevel level = boot::ButtonLevel::Released)
        : recovery_(log_, level)
    {
        fakes::arrangeProductionRunningBesideSafe(recovery_.slots);
        health_.setReport(healthAt(boot::kStabilityWindowMs));
        selfTest_.setReport(fixtures::passedReport());
    }

    /// Application over the board's fakes.
    // uses-cert: stamp GOLD C0D5-D62E-37B4-FC96
    boot::Application application()
    {
        return boot::Application(services());
    }

    /// Services that wire the fakes of this board.
    // uses-cert: stamp GOLD DD9E-D5B6-C619-6AAA
    boot::Services services()
    {
        return boot::Services{guard_, recovery_.services(),
                              network_.services(), health_, selfTest_};
    }

    fakes::CallLog log_;
    fakes::FakeResetHistory history_{log_};
    boot::BootLoopGuard guard_{history_, boot::kMaxAbnormalResets};
    RecoveryFakes recovery_;
    NetworkFakes network_{log_};
    fakes::FakeHealthSource health_;
    fakes::FakeSelfTestSource selfTest_;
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
// uses-cert: stamp GOLD DBEF-F77A-CF96-C2B8
TEST_F(ApplicationTest, GuardGoToSafeStopsTheStart)
{
    history_.setLastReset(boot::ResetKind::Panic);
    history_.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    auto app = application();
    const auto outcome = app.startOrder();
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
    EXPECT_EQ(log_.countOf("http.start"), 0U);
}

/// With the safe image already running, a request to go to safe boots nothing.
// uses-cert: stamp GOLD 476C-E088-7A51-0362
TEST_F(ApplicationTest, GoToSafeWhileSafeRunsBootsNothing)
{
    recovery_.slots.setRunning(kSecondSlot);
    history_.setLastReset(boot::ResetKind::Panic);
    history_.setAbnormalCount(boot::kMaxAbnormalResets - 1);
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
// uses-cert: stamp GOLD D77A-9DCC-F428-26F9
TEST_F(ApplicationTest, NothingIsConfirmedBeforeTheWindow)
{
    auto app = application();
    static_cast<void>(app.startOrder());
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    static_cast<void>(app.confirmTick(boot::kStabilityWindowMs - 1));
    EXPECT_EQ(log_.countOf("control.confirm"), 0U);
    static_cast<void>(app.confirmTick(boot::kStabilityWindowMs));
    EXPECT_EQ(log_.countOf("control.confirm"), 1U);
}
