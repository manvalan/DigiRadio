// uses-cert: stamp-file GOLD 0CF7-C14F-73E2-AF5D
/// @file
/// Host tests of the timeline that reads the BOOT button in the recovery
/// window.

#include <cstdint>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/recovery_button_timeline.hpp"
#include "test_constants.hpp"

namespace {

/// Uptime of the second sample after the first one of a press.
constexpr core::Delay<core::ms> kSecondSample = boot::kButtonPoll * 2;

/// Uptime of the third sample, after two samples of the same press.
constexpr core::Delay<core::ms> kThirdSample =
    kSecondSample + boot::kButtonPoll;

}  // namespace

/// Fixture with a timeline built from the boot constants.
// uses-cert: stamp GOLD 584E-B7B8-C874-5C87
class RecoveryButtonTimelineTest : public ::testing::Test {
protected:
    boot::RecoveryButtonTimeline timeline_{boot::kRecoveryWindow,
                                           boot::kRecoveryHold};

    /// Samples the button pressed at the given uptime.
    // uses-cert: stamp GOLD 0E1D-4761-9585-A47F
    void pressAt(core::Delay<core::ms> elapsed)
    {
        timeline_.sample(elapsed, boot::ButtonLevel::Pressed);
    }

    /// Samples the button released at the given uptime.
    // uses-cert: stamp GOLD AFAA-C7B8-14FE-1A6B
    void releaseAt(core::Delay<core::ms> elapsed)
    {
        timeline_.sample(elapsed, boot::ButtonLevel::Released);
    }
};

// uses-cert: stamp GOLD 0E1B-3CBA-F992-2C44
TEST_F(RecoveryButtonTimelineTest, WaitsBeforeAnyPress)
{
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 4B1A-1536-5FE9-1E65
TEST_F(RecoveryButtonTimelineTest, ShortPressStaysWaiting)
{
    pressAt(core::Delay<core::ms>{0});
    releaseAt(boot::kButtonPoll);
    releaseAt(kSecondSample);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 2C73-BF47-21DD-5BC0
TEST_F(RecoveryButtonTimelineTest, HoldOneMillisecondShortIsStillWaiting)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold - core::Delay<core::ms>{1});
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD D981-CF44-8C32-31A2
TEST_F(RecoveryButtonTimelineTest, HoldExactlyCompletesToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 2CB5-61B3-0CA1-E45A
TEST_F(RecoveryButtonTimelineTest, HoldOneMillisecondPastCompletesToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold + core::Delay<core::ms>{1});
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 8C72-95DE-18A1-247C
TEST_F(RecoveryButtonTimelineTest, PressStartedAfterWindowIsIgnored)
{
    pressAt(boot::kRecoveryWindow);
    pressAt(boot::kRecoveryWindow + boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::None);
}

// uses-cert: stamp GOLD 9463-531D-207B-809D
TEST_F(RecoveryButtonTimelineTest, PressStartedOneMillisecondBeforeWindowEnd)
{
    pressAt(boot::kRecoveryWindow - core::Delay<core::ms>{1});
    pressAt(boot::kRecoveryWindow - core::Delay<core::ms>{1} +
            boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 542C-0C3F-9461-5A47
TEST_F(RecoveryButtonTimelineTest, WindowWithoutPressExpiresToNone)
{
    releaseAt(boot::kRecoveryWindow);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::None);
}

// uses-cert: stamp GOLD D8BB-2338-5E98-3F32
TEST_F(RecoveryButtonTimelineTest, BounceShorterThanDebounceKeepsHold)
{
    pressAt(core::Delay<core::ms>{0});
    releaseAt(boot::kButtonPoll);
    pressAt(kSecondSample);
    pressAt(boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD DBE9-0257-0384-349C
TEST_F(RecoveryButtonTimelineTest, ConfirmedReleaseRestartsTheHold)
{
    pressAt(core::Delay<core::ms>{0});
    releaseAt(boot::kButtonPoll);
    releaseAt(kSecondSample);
    pressAt(kThirdSample);
    pressAt(kThirdSample + boot::kRecoveryHold - core::Delay<core::ms>{1});
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
    pressAt(kThirdSample + boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD D468-7424-4AD3-F0C2
TEST_F(RecoveryButtonTimelineTest, CompletedDecisionStaysGoToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold);
    releaseAt(boot::kRecoveryHold + boot::kButtonPoll);
    releaseAt(boot::kRecoveryHold + kSecondSample);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD ED64-24BA-E48E-253E
TEST_F(RecoveryButtonTimelineTest, ResetRestartsTheTimeline)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold);
    timeline_.reset();
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
    pressAt(boot::kButtonPoll);
    pressAt(boot::kButtonPoll + boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD F2DE-8937-FA9E-BFDC
TEST_F(RecoveryButtonTimelineTest, HoldOfNinePointNineSecondsIsStillWaiting)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot_test::kShortHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 3351-BB5D-0EBF-4549
TEST_F(RecoveryButtonTimelineTest, HoldOfTenSecondsCompletesToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot_test::kExpectedHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}
