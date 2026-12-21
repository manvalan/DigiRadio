// uses-cert: stamp-file GOLD C103-386B-1D1E-861E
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
// uses-cert: stamp GOLD 7E12-4DD4-F009-5B91
struct Press {
    /// Start of the press.
    std::uint32_t fromMs;
    /// First instant after the press.
    std::uint32_t untilMs;
    /// Whether the contact bounces at every sample.
    Contact contact = Contact::Steady;
};

/// A press held for exactly the hold time from the given instant.
// uses-cert: stamp GOLD A6A6-03FF-5977-EA8D
Press heldFrom(std::uint32_t fromMs)
{
    return Press{fromMs, fromMs + boot::kRecoveryHoldMs + boot::kButtonPollMs};
}

/// Time the start has spent between samples of the button.
// uses-cert: stamp GOLD 9734-7D1F-3506-D2CF
std::uint32_t waitedMs(const fakes::CallLog& log)
{
    return static_cast<std::uint32_t>(log.countOf("delay.wait")) *
           boot::kButtonPollMs;
}

/// BOOT button that follows a press, on the time the start has waited.
// uses-cert: stamp GOLD 67DC-8B3C-954C-E01A
class ScriptedButton : public boot::IButton {
public:
    /// Binds the button to the log and to the press it plays.
    // uses-cert: stamp GOLD 135C-F0F3-AEA4-0AAF
    ScriptedButton(fakes::CallLog& log, Press press) noexcept
        : log_(log), press_(press)
    {
    }

    /// Level of the button at this read; every read is logged.
    // uses-cert: stamp GOLD 09A1-47AD-2750-DC8E
    [[nodiscard]] boot::ButtonLevel read() const override
    {
        const std::uint32_t nowMs = waitedMs(log_);
        log_.record("button.read");
        if (nowMs < press_.fromMs || nowMs >= press_.untilMs) {
            return boot::ButtonLevel::Released;
        }
        return levelInPress(nowMs);
    }

private:
    // uses-cert: stamp GOLD EA87-E4D1-A1AA-FD57
    [[nodiscard]] boot::ButtonLevel levelInPress(std::uint32_t nowMs) const
    {
        const std::uint32_t poll =
            (nowMs - press_.fromMs) / boot::kButtonPollMs;
        const bool open =
            press_.contact == Contact::Chattering && poll % 2 == 1;
        return open ? boot::ButtonLevel::Released : boot::ButtonLevel::Pressed;
    }

    fakes::CallLog& log_;
    Press press_;
};

/// A board whose BOOT button plays one press over the recovery window.
// uses-cert: stamp GOLD A04D-C35A-9E2F-1293
class TimedPressTest : public ApplicationTest {
protected:
    /// Runs the start order with the button following the press.
    // uses-cert: stamp GOLD 69B5-883A-D647-B17D
    [[nodiscard]] std::expected<boot::StartOutcome, boot::BootError> startWith(
        Press press)
    {
        ScriptedButton button(log_, press);
        boot::Services wired = services();
        boot::Application app(boot::Services{
            wired.guard, recoveryWith(button), wired.network, wired.health,
            wired.selfTest});
        return app.startOrder();
    }

private:
    // uses-cert: stamp GOLD 13EA-4C85-3FA7-4D4C
    [[nodiscard]] boot::RecoveryServices recoveryWith(boot::IButton& button)
    {
        boot::RecoveryServices recovery = recovery_.services();
        return boot::RecoveryServices{button, recovery.delay, recovery.slots,
                                      recovery.control};
    }
};

}  // namespace

/// A press begun in the window is followed to the end of its hold.
// uses-cert: stamp GOLD 24B4-42AB-3131-5D05
TEST_F(TimedPressTest, PressAt2500HeldGoesToSafe)
{
    const auto outcome = startWith(heldFrom(boot_test::kLatePressMs));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
}

/// The last sample of the window still starts a press that counts.
// uses-cert: stamp GOLD 31DF-B3E4-6384-DA5D
TEST_F(TimedPressTest, PressAtLastSampleHeldGoesToSafe)
{
    const auto outcome = startWith(heldFrom(boot_test::kLastSamplePressMs));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
}

/// A press begun when the window closes is ignored, and the sampling ends.
// uses-cert: stamp GOLD A072-9505-86AE-EA8A
TEST_F(TimedPressTest, PressAtWindowEndIsIgnored)
{
    const auto outcome = startWith(heldFrom(boot::kRecoveryWindowMs));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
    EXPECT_EQ(waitedMs(log_), boot::kRecoveryWindowMs);
}

/// A late press that is let go ends the sampling at the release.
// uses-cert: stamp GOLD C056-BD33-7D63-BE38
TEST_F(TimedPressTest, LatePressReleasedEndsAtTheRelease)
{
    const auto outcome = startWith(Press{boot_test::kLastSamplePressMs,
                                         boot_test::kReleaseAfterWindowMs});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::Continued);
    EXPECT_EQ(waitedMs(log_), boot_test::kReleaseSeenMs);
}

/// A contact that bounces at every sample counts as held by the debounce,
/// and the sampling still ends within its limit.
// uses-cert: stamp GOLD 5946-A803-FB5D-ACE1
TEST_F(TimedPressTest, ChatteringContactEndsWithinTheLimit)
{
    const auto outcome = startWith(Press{
        boot_test::kLastSamplePressMs, UINT32_MAX, Contact::Chattering});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(*outcome, boot::StartOutcome::SafeRequested);
    EXPECT_LE(waitedMs(log_), boot_test::kExpectedSamplingLimitMs);
}

/// The hard limit of the sampling is the window plus the hold.
// uses-cert: stamp GOLD D84F-4FD2-6B64-DBC7
TEST(RecoverySamplingLimit, IsTheWindowPlusTheHold)
{
    EXPECT_EQ(boot::kRecoverySamplingLimitMs,
              boot_test::kExpectedSamplingLimitMs);
}
