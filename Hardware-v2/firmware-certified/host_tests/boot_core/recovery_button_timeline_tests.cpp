// uses-cert: stamp-file GOLD CC7E-BEDE-E919-64BE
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
// uses-cert: stamp GOLD C099-5C57-57AF-B328
class RecoveryButtonTimelineTest : public ::testing::Test {
protected:
    boot::RecoveryButtonTimeline timeline_{boot::kRecoveryWindow,
                                           boot::kRecoveryHold};

    /// Samples the button pressed at the given uptime.
    // uses-cert: stamp GOLD 67B7-ED82-F9D1-DCD4
    void pressAt(core::Delay<core::ms> elapsed)
    {
        timeline_.sample(elapsed, boot::ButtonLevel::Pressed);
    }

    /// Samples the button released at the given uptime.
    // uses-cert: stamp GOLD 9189-8223-3B85-9E34
    void releaseAt(core::Delay<core::ms> elapsed)
    {
        timeline_.sample(elapsed, boot::ButtonLevel::Released);
    }
};

// uses-cert: stamp GOLD 5664-CC27-6451-80FA
TEST_F(RecoveryButtonTimelineTest, WaitsBeforeAnyPress)
{
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 89B0-8023-E74E-2416
TEST_F(RecoveryButtonTimelineTest, ShortPressStaysWaiting)
{
    pressAt(core::Delay<core::ms>{0});
    releaseAt(boot::kButtonPoll);
    releaseAt(kSecondSample);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD FE9B-DD74-A086-87D1
TEST_F(RecoveryButtonTimelineTest, HoldOneMillisecondShortIsStillWaiting)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold - core::Delay<core::ms>{1});
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 7298-9F6A-26AC-E484
TEST_F(RecoveryButtonTimelineTest, HoldExactlyCompletesToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 64AA-A8A0-213C-5341
TEST_F(RecoveryButtonTimelineTest, HoldOneMillisecondPastCompletesToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold + core::Delay<core::ms>{1});
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD F585-49ED-BF85-C55F
TEST_F(RecoveryButtonTimelineTest, PressStartedAfterWindowIsIgnored)
{
    pressAt(boot::kRecoveryWindow);
    pressAt(boot::kRecoveryWindow + boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::None);
}

// uses-cert: stamp GOLD DEAE-F297-AC8C-E774
TEST_F(RecoveryButtonTimelineTest, PressStartedOneMillisecondBeforeWindowEnd)
{
    pressAt(boot::kRecoveryWindow - core::Delay<core::ms>{1});
    pressAt(boot::kRecoveryWindow - core::Delay<core::ms>{1} +
            boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD E88A-CCC1-EE7E-1254
TEST_F(RecoveryButtonTimelineTest, WindowWithoutPressExpiresToNone)
{
    releaseAt(boot::kRecoveryWindow);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::None);
}

// uses-cert: stamp GOLD B4FF-CDF7-5608-504B
TEST_F(RecoveryButtonTimelineTest, BounceShorterThanDebounceKeepsHold)
{
    pressAt(core::Delay<core::ms>{0});
    releaseAt(boot::kButtonPoll);
    pressAt(kSecondSample);
    pressAt(boot::kRecoveryHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 0D85-8B74-D8F9-392C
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

// uses-cert: stamp GOLD 3788-EA4B-37D7-DA4F
TEST_F(RecoveryButtonTimelineTest, CompletedDecisionStaysGoToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot::kRecoveryHold);
    releaseAt(boot::kRecoveryHold + boot::kButtonPoll);
    releaseAt(boot::kRecoveryHold + kSecondSample);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}

// uses-cert: stamp GOLD 6F54-5701-07D6-9BF4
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

// uses-cert: stamp GOLD B1B0-3D97-0244-0569
TEST_F(RecoveryButtonTimelineTest, HoldOfNinePointNineSecondsIsStillWaiting)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot_test::kShortHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::Waiting);
}

// uses-cert: stamp GOLD 80D5-2002-0528-F35E
TEST_F(RecoveryButtonTimelineTest, HoldOfTenSecondsCompletesToSafe)
{
    pressAt(core::Delay<core::ms>{0});
    pressAt(boot_test::kExpectedHold);
    EXPECT_EQ(timeline_.action(), boot::ButtonAction::GoToSafe);
}
