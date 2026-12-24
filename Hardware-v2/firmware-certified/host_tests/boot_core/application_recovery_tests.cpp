// uses-cert: stamp-file GOLD 2FEE-4140-69E0-9A10
/// @file
/// Host tests of the start order around the recovery: how long the button is
/// followed after the window.

#include <cstdint>
#include <expected>

#include <gtest/gtest.h>

#include "application_fixtures.hpp"
#include "test_constants.hpp"

namespace {

/// How the button behaves while it is being pressed.
enum class Contact { Steady, Chattering };

/// The one press of a scripted button, in time since the start of the window.
// uses-cert: stamp GOLD A454-74B2-134A-1E1D
struct Press {
    /// Start of the press.
    core::Delay<core::ms> from{0};
    /// First instant after the press.
    core::Delay<core::ms> until{0};
    /// Whether the contact bounces at every sample.
    Contact contact = Contact::Steady;
};

/// A press held for exactly the hold time from the given instant.
// uses-cert: stamp GOLD 07FE-0B1A-9A61-E04D
Press heldFrom(core::Delay<core::ms> from)
{
    return Press{from, from + boot::kRecoveryHold + boot::kButtonPoll};
}

/// A press from the given instant, sampled for the last time after the given
/// hold.
// uses-cert: stamp GOLD 103E-99DC-DD3B-EA0E
Press pressedFor(core::Delay<core::ms> from, core::Delay<core::ms> hold)
{
    return Press{from, from + hold + boot::kButtonPoll};
}

/// Whether the press covers the given instant.
// uses-cert: stamp GOLD D185-BC12-BBC5-56A4
bool covers(const Press& press, core::Delay<core::ms> now)
{
    return now >= press.from && now < press.until;
}

/// Time the start has spent between samples of the button.
// uses-cert: stamp GOLD 1CA9-563B-F1D3-16F0
core::Delay<core::ms> waited(const fakes::CallLog& log)
{
    return boot::kButtonPoll *
           static_cast<std::uint32_t>(log.countOf("delay.wait"));
}

/// BOOT button that follows up to two presses, on the time the start waited.
// uses-cert: stamp GOLD E2F2-49DB-C543-067B
class ScriptedButton : public boot::IButton {
public:
    /// Binds the button to the log and to the presses it plays.
    // uses-cert: stamp GOLD 4637-2BF5-C6FB-A19E
    ScriptedButton(fakes::CallLog& log, Press press, Press again) noexcept
        : log_(log), press_(press), again_(again)
    {
    }

    /// Level of the button at this read; every read is logged.
    // uses-cert: stamp GOLD A749-BF76-9F35-CB87
    [[nodiscard]] boot::ButtonLevel read() const override
    {
        const core::Delay<core::ms> now = waited(log_);
        log_.record("button.read");
        if (covers(press_, now)) {
            return levelInPress(press_, now);
        }
        if (covers(again_, now)) {
            return levelInPress(again_, now);
        }
        return boot::ButtonLevel::Released;
    }

private:
    // uses-cert: stamp GOLD 68F1-BF46-F110-6530
    [[nodiscard]] static boot::ButtonLevel levelInPress(
        const Press& press, core::Delay<core::ms> now)
    {
        const std::uint32_t poll =
            (now - press.from).value() / boot::kButtonPoll.value();
        const bool open =
            press.contact == Contact::Chattering && poll % 2 == 1;
        return open ? boot::ButtonLevel::Released : boot::ButtonLevel::Pressed;
    }

    fakes::CallLog& log_;
    Press press_;
    Press again_;
};

/// A board whose BOOT button plays its presses over the recovery window.
// uses-cert: stamp GOLD 6AE2-89BB-3E56-B83B
class TimedPressTest : public ApplicationTest {
protected:
    /// Runs the start order with the button following the presses.
    // uses-cert: stamp GOLD E49B-3747-5345-2C33
    [[nodiscard]] std::expected<boot::StartOutcome, boot::BootError> startWith(
        Press press, Press again = Press{})
    {
        ScriptedButton button(log_, press, again);
        boot::Services wired = services();
        boot::Application app(boot::Services{
            wired.guard, recoveryWith(button), wired.network, wired.health,
            wired.selfTest, wired.conditions, wired.waysIn});
        return app.startOrder();
    }

private:
    // uses-cert: stamp GOLD 240A-443C-FE65-28FD
    [[nodiscard]] boot::RecoveryServices recoveryWith(boot::IButton& button)
    {
        boot::RecoveryServices recovery = recovery_.services();
        return boot::RecoveryServices{button, recovery.delay, recovery.slots,
                                      recovery.control, recovery.safeReturn,
                                      recovery.brownouts};
    }
};

}  // namespace

/// A press begun in the window is followed to the end of its hold.
// uses-cert: stamp GOLD CE06-B101-0D94-3B9D
TEST_F(TimedPressTest, PressAt2500HeldGoesToSafe)
{
    const auto outcome = startWith(heldFrom(boot_test::kLatePress));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
}

/// The last sample of the window still starts a press that counts.
// uses-cert: stamp GOLD D59E-030A-088C-CCA5
TEST_F(TimedPressTest, PressAtLastSampleHeldGoesToSafe)
{
    const auto outcome = startWith(heldFrom(boot_test::kLastSamplePress));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
}

/// A press begun when the window closes is ignored, and the sampling ends.
// uses-cert: stamp GOLD 9B89-882D-9C1D-C1C1
TEST_F(TimedPressTest, PressAtWindowEndIsIgnored)
{
    const auto outcome = startWith(heldFrom(boot::kRecoveryWindow));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
    EXPECT_EQ(waited(log_), boot::kRecoveryWindow);
}

/// A late press that is let go ends the sampling at the release.
// uses-cert: stamp GOLD 0033-1899-2405-836D
TEST_F(TimedPressTest, LatePressReleasedEndsAtTheRelease)
{
    const auto outcome = startWith(Press{boot_test::kLastSamplePress,
                                         boot_test::kReleaseAfterWindow});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(waited(log_), boot_test::kReleaseSeen);
}

/// A contact that bounces at every sample counts as held by the debounce,
/// and the sampling still ends within its limit.
// uses-cert: stamp GOLD D2BA-E339-C37A-137D
TEST_F(TimedPressTest, ChatteringContactEndsWithinTheLimit)
{
    const auto outcome = startWith(Press{
        boot_test::kLastSamplePress,
        core::Delay<core::ms>{UINT32_MAX}, Contact::Chattering});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_LE(waited(log_), boot_test::kExpectedSamplingLimit);
}

/// With no press the start leaves the window when it closes.
// uses-cert: stamp GOLD CE91-789B-384F-A24D
TEST_F(TimedPressTest, NoPressLeavesAtTheWindow)
{
    const auto outcome = startWith(Press{});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(waited(log_), boot_test::kExpectedWindow);
}

/// Ten seconds held from a press begun in the window go to safe.
// uses-cert: stamp GOLD ABD4-8F84-FA2F-C2F1
TEST_F(TimedPressTest, TenSecondsHeldGoesToSafe)
{
    const auto outcome = startWith(
        pressedFor(boot_test::kLatePress, boot_test::kExpectedHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(waited(log_),
              boot_test::kLatePress + boot_test::kExpectedHold);
}

/// A press let go just before ten seconds does nothing.
// uses-cert: stamp GOLD 2777-FA21-DC74-2D64
TEST_F(TimedPressTest, NinePointNineSecondsHeldDoesNothing)
{
    const auto outcome = startWith(
        Press{boot_test::kLatePress,
              boot_test::kLatePress + boot_test::kShortHold});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// A press let go at nine seconds of hold does nothing.
// uses-cert: stamp GOLD 075D-D875-7B7D-42A7
TEST_F(TimedPressTest, ReleasedAtNineSecondsDoesNothing)
{
    const auto outcome = startWith(
        Press{boot_test::kLatePress,
              boot_test::kLatePress + boot_test::kEarlyReleaseHold});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// A press begun after the window, however long, does nothing.
// uses-cert: stamp GOLD 6F12-98B9-126A-96A8
TEST_F(TimedPressTest, PressAfterTheWindowDoesNothing)
{
    const auto outcome = startWith(
        pressedFor(boot_test::kPressAfterWindow, boot_test::kExpectedHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(waited(log_), boot_test::kExpectedWindow);
}

/// A new press inside the window starts its hold from zero.
// uses-cert: stamp GOLD C7B2-E133-961E-5FD1
TEST_F(TimedPressTest, NewPressInTheWindowStartsFromZero)
{
    const auto outcome = startWith(
        Press{boot_test::kFirstPress, boot_test::kFirstRelease},
        pressedFor(boot_test::kSecondPress, boot_test::kExpectedHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(waited(log_), boot_test::kSecondPressCompleted);
}

/// The time of a press that was let go is not added to the next one.
// uses-cert: stamp GOLD A53E-1D2E-54D0-B6F9
TEST_F(TimedPressTest, TwoShortPressesDoNotAddUp)
{
    const auto outcome = startWith(
        Press{boot_test::kFirstPress, boot_test::kFirstRelease},
        pressedFor(boot_test::kSecondPress, boot_test::kPartialHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// A new press begun after the window does not count.
// uses-cert: stamp GOLD 6458-9DCE-D208-E90D
TEST_F(TimedPressTest, NewPressAfterTheWindowDoesNotCount)
{
    const auto outcome = startWith(
        Press{boot_test::kFirstPress, boot_test::kFirstRelease},
        pressedFor(boot_test::kPressAfterWindow, boot_test::kExpectedHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// Held from the start of the window, the hold alone decides. On the board
/// this gesture may not reach the firmware: host logic only.
// uses-cert: stamp GOLD 8725-359F-2347-234B
TEST_F(TimedPressTest, HeldFromTheStartGoesToSafe)
{
    const auto outcome = startWith(
        pressedFor(core::Delay<core::ms>{0}, boot_test::kExpectedHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(waited(log_), boot_test::kExpectedHold);
}

/// The hard limit of the sampling is the window plus the hold.
// uses-cert: stamp GOLD 35EA-186B-29B6-FFF3
TEST(RecoverySamplingLimit, IsTheWindowPlusTheHold)
{
    EXPECT_EQ(boot::kRecoverySamplingLimit,
              boot_test::kExpectedSamplingLimit);
}

/// Which step of the return to the safe image fails.
// uses-cert: stamp GOLD 4DFA-31F7-59BC-E8F1
class FailedSafeReturnTest : public TimedPressTest {
protected:
    /// Makes the safe slot unreadable.
    // uses-cert: stamp GOLD 9B20-78E0-86AA-6858
    void failDescribe() { recovery_.slots.failRead(kSecondSlot); }

    /// Makes the activation of the safe slot fail.
    // uses-cert: stamp GOLD EFAE-AEDE-AD76-DDFF
    void failSelect() { recovery_.control.failSelect(); }

    /// Makes this boot the one at which the guard asks for the safe image.
    // uses-cert: stamp GOLD DB48-CB11-273D-0183
    void makeGuardAskSafe()
    {
        guarding_.history.setLastReset(boot::ResetKind::Panic);
        guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    }

    /// The boot went on: stack, station and server started, and the failure
    /// is published.
    // uses-cert: stamp GOLD 77FF-B1C2-97C4-C18B
    void expectBootContinued(
        const std::expected<boot::StartOutcome, boot::BootError>& outcome)
    {
        expectServing(outcome, boot::StartOutcome::Continued);
        EXPECT_EQ(recovery_.safeReturn.get(), boot::SafeReturnStatus::Failed);
    }

    /// The boot went on in minimal mode, with the same services started.
    // uses-cert: stamp GOLD E6B2-4EEE-51CD-1EE6
    void expectMinimalMode(
        const std::expected<boot::StartOutcome, boot::BootError>& outcome)
    {
        expectServing(outcome, boot::StartOutcome::MinimalMode);
        EXPECT_EQ(recovery_.safeReturn.get(),
                  boot::SafeReturnStatus::MinimalMode);
    }

private:
    // uses-cert: stamp GOLD BCC6-ECBB-3519-9759
    void expectServing(
        const std::expected<boot::StartOutcome, boot::BootError>& outcome,
        boot::StartOutcome expected)
    {
        ASSERT_TRUE(outcome.has_value());
        EXPECT_EQ(*outcome, expected);
        EXPECT_EQ(log_.countOf("stack.start"), 1U);
        EXPECT_EQ(log_.countOf("wifi.connect"), 1U);
        EXPECT_EQ(log_.countOf("http.start"), 1U);
        EXPECT_EQ(log_.countOf("control.restart"), 0U);
    }
};

/// The button asks for safe and the slot cannot be read.
// uses-cert: stamp GOLD 7303-D32D-390A-3C2A
TEST_F(FailedSafeReturnTest, ButtonWithUnreadableSlotContinues)
{
    failDescribe();
    expectBootContinued(startWith(heldFrom(core::Delay<core::ms>{0})));
}

/// The button asks for safe and the activation is refused.
// uses-cert: stamp GOLD B7D1-6F9A-49AD-2677
TEST_F(FailedSafeReturnTest, ButtonWithRefusedActivationContinues)
{
    failSelect();
    expectBootContinued(startWith(heldFrom(core::Delay<core::ms>{0})));
}

/// The guard asks for safe and the slot cannot be read.
// uses-cert: stamp GOLD 4254-312B-0BB5-572F
TEST_F(FailedSafeReturnTest, GuardWithUnreadableSlotStaysInMinimalMode)
{
    makeGuardAskSafe();
    failDescribe();
    expectMinimalMode(application().startOrder());
}

/// The guard asks for safe and the activation is refused.
// uses-cert: stamp GOLD 9F06-6626-24BD-7F1A
TEST_F(FailedSafeReturnTest, GuardWithRefusedActivationStaysInMinimalMode)
{
    makeGuardAskSafe();
    failSelect();
    expectMinimalMode(application().startOrder());
}

/// With no server and no safe image the start still ends with the error.
// uses-cert: stamp GOLD 6701-890A-1712-6357
TEST_F(FailedSafeReturnTest, ServerAndSafeBothFailingIsAnError)
{
    failSelect();
    network_.http.failStart();
    const auto outcome = application().startOrder();
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), boot::BootError::ActivationFailed);
    EXPECT_EQ(recovery_.safeReturn.get(), boot::SafeReturnStatus::Failed);
}

/// A start that asks for nothing publishes no failure.
// uses-cert: stamp GOLD 2807-BB35-31BE-AE4F
TEST_F(FailedSafeReturnTest, OrdinaryStartPublishesNoFailure)
{
    static_cast<void>(application().startOrder());
    EXPECT_EQ(recovery_.safeReturn.get(), boot::SafeReturnStatus::NotFailed);
}
