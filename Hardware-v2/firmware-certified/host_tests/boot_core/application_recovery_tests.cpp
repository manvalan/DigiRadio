// uses-cert: stamp-file GOLD 2609-63CE-19D6-D34F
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
// uses-cert: stamp GOLD AD55-F6EB-3251-D753
struct Press {
    /// Start of the press.
    core::Delay<core::ms> from{0};
    /// First instant after the press.
    core::Delay<core::ms> until{0};
    /// Whether the contact bounces at every sample.
    Contact contact = Contact::Steady;
};

/// A press held for exactly the hold time from the given instant.
// uses-cert: stamp GOLD 6390-19EA-91DD-812D
Press heldFrom(core::Delay<core::ms> from)
{
    return Press{from, from + boot::kRecoveryHold + boot::kButtonPoll};
}

/// A press from the given instant, sampled for the last time after the given
/// hold.
// uses-cert: stamp GOLD 26E1-5CA9-D8FE-8D2E
Press pressedFor(core::Delay<core::ms> from, core::Delay<core::ms> hold)
{
    return Press{from, from + hold + boot::kButtonPoll};
}

/// Whether the press covers the given instant.
// uses-cert: stamp GOLD 1A2D-97D5-C1A9-18BA
bool covers(const Press& press, core::Delay<core::ms> now)
{
    return now >= press.from && now < press.until;
}

/// Time the start has spent between samples of the button.
// uses-cert: stamp GOLD AA76-4320-C050-9DFC
core::Delay<core::ms> waited(const fakes::CallLog& log)
{
    return boot::kButtonPoll *
           static_cast<std::uint32_t>(log.countOf("delay.wait"));
}

/// BOOT button that follows up to two presses, on the time the start waited.
// uses-cert: stamp GOLD 6B8E-095A-D158-0735
class ScriptedButton : public boot::IButton {
public:
    /// Binds the button to the log and to the presses it plays.
    // uses-cert: stamp GOLD DB97-8A53-1784-21E5
    ScriptedButton(fakes::CallLog& log, Press press, Press again) noexcept
        : log_(log), press_(press), again_(again)
    {
    }

    /// Level of the button at this read; every read is logged.
    // uses-cert: stamp GOLD 08A2-9A4B-D3E0-2423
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
    // uses-cert: stamp GOLD B43F-F51A-8429-E4FD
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
// uses-cert: stamp GOLD 5648-E3A9-B12B-47BF
class TimedPressTest : public ApplicationTest {
protected:
    /// Runs the start order with the button following the presses.
    // uses-cert: stamp GOLD C877-2A29-6C3A-9516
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
    // uses-cert: stamp GOLD F72C-0F9C-0D16-4E65
    [[nodiscard]] boot::RecoveryServices recoveryWith(boot::IButton& button)
    {
        boot::RecoveryServices recovery = recovery_.services();
        return boot::RecoveryServices{button, recovery.delay, recovery.slots,
                                      recovery.control, recovery.safeReturn,
                                      recovery.brownouts, recovery.safeWay};
    }
};

}  // namespace

/// A press begun in the window is followed to the end of its hold.
// uses-cert: stamp GOLD 7964-B2F7-55A6-223D
TEST_F(TimedPressTest, PressAt2500HeldGoesToSafe)
{
    const auto outcome = startWith(heldFrom(boot_test::kLatePress));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
}

/// The last sample of the window still starts a press that counts.
// uses-cert: stamp GOLD 17F8-D82C-5D22-6F2D
TEST_F(TimedPressTest, PressAtLastSampleHeldGoesToSafe)
{
    const auto outcome = startWith(heldFrom(boot_test::kLastSamplePress));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
}

/// A press begun when the window closes is ignored, and the sampling ends.
// uses-cert: stamp GOLD 38DE-14FF-3C39-A136
TEST_F(TimedPressTest, PressAtWindowEndIsIgnored)
{
    const auto outcome = startWith(heldFrom(boot::kRecoveryWindow));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
    EXPECT_EQ(waited(log_), boot::kRecoveryWindow);
}

/// A late press that is let go ends the sampling at the release.
// uses-cert: stamp GOLD 96D8-DE2A-33E9-3814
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
// uses-cert: stamp GOLD 6B01-C645-B360-3CB8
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
// uses-cert: stamp GOLD 7349-0292-6263-BD75
TEST_F(TimedPressTest, NoPressLeavesAtTheWindow)
{
    const auto outcome = startWith(Press{});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(waited(log_), boot_test::kExpectedWindow);
}

/// Ten seconds held from a press begun in the window go to safe.
// uses-cert: stamp GOLD 3912-7DCA-DBFF-C565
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
// uses-cert: stamp GOLD 9470-F4C2-666D-ACFF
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
// uses-cert: stamp GOLD F3DE-AF00-0C64-92E3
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
// uses-cert: stamp GOLD F056-B93E-0EC9-B02C
TEST_F(TimedPressTest, PressAfterTheWindowDoesNothing)
{
    const auto outcome = startWith(
        pressedFor(boot_test::kPressAfterWindow, boot_test::kExpectedHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(waited(log_), boot_test::kExpectedWindow);
}

/// A new press inside the window starts its hold from zero.
// uses-cert: stamp GOLD 9041-A8D6-F6D3-05B6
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
// uses-cert: stamp GOLD 7650-7790-69B4-3379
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
// uses-cert: stamp GOLD 85F7-0550-65C5-3D6C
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
// uses-cert: stamp GOLD 2957-D7F0-566B-8405
TEST_F(TimedPressTest, HeldFromTheStartGoesToSafe)
{
    const auto outcome = startWith(
        pressedFor(core::Delay<core::ms>{0}, boot_test::kExpectedHold));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(waited(log_), boot_test::kExpectedHold);
}

/// The hard limit of the sampling is the window plus the hold.
// uses-cert: stamp GOLD C121-347F-BC30-5F05
TEST(RecoverySamplingLimit, IsTheWindowPlusTheHold)
{
    EXPECT_EQ(boot::kRecoverySamplingLimit,
              boot_test::kExpectedSamplingLimit);
}

/// Which step of the return to the safe image fails.
// uses-cert: stamp GOLD F326-011D-CE25-D553
class FailedSafeReturnTest : public TimedPressTest {
protected:
    /// Makes the safe slot unreadable.
    // uses-cert: stamp GOLD E4EB-3B7B-BD19-838A
    void failDescribe() { recovery_.slots.failRead(kSecondSlot); }

    /// Makes the activation of the safe slot fail.
    // uses-cert: stamp GOLD F125-AC56-B572-EFCA
    void failSelect() { recovery_.control.failSelect(); }

    /// Makes this boot the one at which the guard asks for the safe image.
    // uses-cert: stamp GOLD B37A-A86A-B5EC-6F0A
    void makeGuardAskSafe()
    {
        guarding_.history.setLastReset(boot::ResetKind::Panic);
        guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets - 1);
    }

    /// The boot went on: stack, station and server started, and the failure
    /// is published.
    // uses-cert: stamp GOLD 84BB-29F0-8FC4-E07D
    void expectBootContinued(
        const std::expected<boot::StartOutcome, boot::BootError>& outcome)
    {
        expectServing(outcome, boot::StartOutcome::Continued);
        EXPECT_EQ(recovery_.safeReturn.get(), boot::SafeReturnStatus::Failed);
    }

    /// The boot went on in minimal mode, with the same services started.
    // uses-cert: stamp GOLD DD7D-5338-0676-08EA
    void expectMinimalMode(
        const std::expected<boot::StartOutcome, boot::BootError>& outcome)
    {
        expectServing(outcome, boot::StartOutcome::MinimalMode);
        EXPECT_EQ(recovery_.safeReturn.get(),
                  boot::SafeReturnStatus::MinimalMode);
    }

private:
    // uses-cert: stamp GOLD B155-89BF-E8FE-1A95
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
// uses-cert: stamp GOLD A886-9F51-C92C-7F29
TEST_F(FailedSafeReturnTest, ButtonWithUnreadableSlotContinues)
{
    failDescribe();
    expectBootContinued(startWith(heldFrom(core::Delay<core::ms>{0})));
}

/// The button asks for safe and the activation is refused.
// uses-cert: stamp GOLD 21C8-5336-62FE-81FA
TEST_F(FailedSafeReturnTest, ButtonWithRefusedActivationContinues)
{
    failSelect();
    expectBootContinued(startWith(heldFrom(core::Delay<core::ms>{0})));
}

/// The button asks for safe while the installer rewrites the slot.
// uses-cert: stamp GOLD 85CD-2F8E-C45D-EA04
TEST_F(FailedSafeReturnTest, ASlotBeingRewrittenIsNotChosen)
{
    ASSERT_TRUE(recovery_.safeWay.arbiter.claim(boot::SafeSlotUse::Rewrite));
    expectBootContinued(startWith(heldFrom(core::Delay<core::ms>{0})));
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// Where no safe image is chosen the slot is given back.
// uses-cert: stamp GOLD E07F-B387-D092-31E1
TEST_F(FailedSafeReturnTest, AnUnchosenSlotIsGivenBack)
{
    failSelect();
    expectBootContinued(startWith(heldFrom(core::Delay<core::ms>{0})));
    EXPECT_TRUE(recovery_.safeWay.arbiter.claim(boot::SafeSlotUse::Rewrite));
}

/// The guard asks for safe and the slot cannot be read.
// uses-cert: stamp GOLD 11FD-0734-2B82-46B9
TEST_F(FailedSafeReturnTest, GuardWithUnreadableSlotStaysInMinimalMode)
{
    makeGuardAskSafe();
    failDescribe();
    expectMinimalMode(application().startOrder());
}

/// The guard asks for safe and the activation is refused.
// uses-cert: stamp GOLD 722D-C297-9ADA-663A
TEST_F(FailedSafeReturnTest, GuardWithRefusedActivationStaysInMinimalMode)
{
    makeGuardAskSafe();
    failSelect();
    expectMinimalMode(application().startOrder());
}

/// With no server and no safe image the start still ends with the error.
// uses-cert: stamp GOLD 02EA-3919-6AB1-7C65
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
// uses-cert: stamp GOLD CA82-A0E7-DDF1-8D59
TEST_F(FailedSafeReturnTest, OrdinaryStartPublishesNoFailure)
{
    static_cast<void>(application().startOrder());
    EXPECT_EQ(recovery_.safeReturn.get(), boot::SafeReturnStatus::NotFailed);
}
