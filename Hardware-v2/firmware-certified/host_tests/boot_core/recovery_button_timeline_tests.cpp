// uses-cert: stamp-file GOLD AAFD-5A20-5EB4-F1A3
/// @file
/// Host tests of the timeline that reads the BOOT button in the recovery
/// window.

#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/recovery_button_timeline.hpp"

namespace {

/// Uptime of the second sample after the first one of a press.
constexpr std::uint32_t kSecondSampleMs = 2 * boot::kButtonPollMs;

/// Uptime of the third sample, after two samples of the same press.
constexpr std::uint32_t kThirdSampleMs = kSecondSampleMs + boot::kButtonPollMs;

}  // namespace

/// Fixture with a timeline built from the boot constants.
// uses-cert: stamp GOLD BB76-AE81-E4D1-9BA5
class RecoveryButtonTimelineTest : public ::testing::Test {
protected:
    boot::RecoveryButtonTimeline timeline_{boot::kRecoveryWindowMs,
                                           boot::kRecoveryHoldMs};

    /// Samples the button pressed at the given uptime.
    // uses-cert: stamp GOLD D4AD-1991-0579-484D
    void pressAt(std::uint32_t elapsedMs)
    {
        timeline_.sample(elapsedMs, boot::ButtonLevel::Pressed);
    }

    /// Samples the button released at the given uptime.
    // uses-cert: stamp GOLD 7C51-798D-4C51-FB65
    void releaseAt(std::uint32_t elapsedMs)
    {
        timeline_.sample(elapsedMs, boot::ButtonLevel::Released);
    }
};

// uses-cert: stamp GOLD 0E1B-3CBA-F992-2C44
TEST_F(RecoveryButtonTimelineTest, WaitsBeforeAnyPress)
{
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 55FB-9035-8776-82C9
TEST_F(RecoveryButtonTimelineTest, ShortPressStaysWaiting)
{
    pressAt(0);
    releaseAt(boot::kButtonPollMs);
    releaseAt(kSecondSampleMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD CDCF-FB85-E740-537E
TEST_F(RecoveryButtonTimelineTest, HoldOneMillisecondShortIsStillWaiting)
{
    pressAt(0);
    pressAt(boot::kRecoveryHoldMs - 1);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 6186-07F7-623F-D57E
TEST_F(RecoveryButtonTimelineTest, HoldExactlyCompletesToSafe)
{
    pressAt(0);
    pressAt(boot::kRecoveryHoldMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 361B-6CAE-059C-36B1
TEST_F(RecoveryButtonTimelineTest, HoldOneMillisecondPastCompletesToSafe)
{
    pressAt(0);
    pressAt(boot::kRecoveryHoldMs + 1);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 5698-DB1D-1833-2241
TEST_F(RecoveryButtonTimelineTest, PressStartedAfterWindowIsIgnored)
{
    pressAt(boot::kRecoveryWindowMs);
    pressAt(boot::kRecoveryWindowMs + boot::kRecoveryHoldMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::None);
}

// uses-cert: stamp GOLD D7A1-5579-3C06-B275
TEST_F(RecoveryButtonTimelineTest, PressStartedOneMillisecondBeforeWindowEnd)
{
    pressAt(boot::kRecoveryWindowMs - 1);
    pressAt(boot::kRecoveryWindowMs - 1 + boot::kRecoveryHoldMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 1FF9-03A9-9A68-0836
TEST_F(RecoveryButtonTimelineTest, WindowWithoutPressExpiresToNone)
{
    releaseAt(boot::kRecoveryWindowMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::None);
}

// uses-cert: stamp GOLD 12F1-8FF8-2E9E-9017
TEST_F(RecoveryButtonTimelineTest, BounceShorterThanDebounceKeepsHold)
{
    pressAt(0);
    releaseAt(boot::kButtonPollMs);
    pressAt(kSecondSampleMs);
    pressAt(boot::kRecoveryHoldMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 97F5-8A76-E320-1E37
TEST_F(RecoveryButtonTimelineTest, ConfirmedReleaseRestartsTheHold)
{
    pressAt(0);
    releaseAt(boot::kButtonPollMs);
    releaseAt(kSecondSampleMs);
    pressAt(kThirdSampleMs);
    pressAt(kThirdSampleMs + boot::kRecoveryHoldMs - 1);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
    pressAt(kThirdSampleMs + boot::kRecoveryHoldMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD EF81-616C-43E4-373A
TEST_F(RecoveryButtonTimelineTest, CompletedDecisionStaysGoToSafe)
{
    pressAt(0);
    pressAt(boot::kRecoveryHoldMs);
    releaseAt(boot::kRecoveryHoldMs + boot::kButtonPollMs);
    releaseAt(boot::kRecoveryHoldMs + kSecondSampleMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 6832-F104-256A-67C0
TEST_F(RecoveryButtonTimelineTest, ResetRestartsTheTimeline)
{
    pressAt(0);
    pressAt(boot::kRecoveryHoldMs);
    timeline_.reset();
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
    pressAt(boot::kRecoveryHoldMs);
    pressAt(2 * boot::kRecoveryHoldMs);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}
