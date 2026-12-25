// uses-cert: stamp-file GOLD E91C-A6B8-16D0-0AE1
/// @file
/// Host tests of the touch of the button over the real starter, stopper,
/// analog control and gate.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "../button_core/toggle_fakes.hpp"
#include "listen_rig.hpp"
#include "power/listening_constants.hpp"

using button::ToggleOutcome;
using listen_test::kAsked;
using listen_test::kSettled;

namespace {

/// The toggle over the starter and the stopper of the listening rig.
// uses-cert: stamp GOLD 2D89-0CA4-755A-1800
struct TouchRig : listen_test::ListenRig {
    /// Whether an update is being received.
    button_test::FakeUpdate update{};
    /// The toggle under test.
    button::PowerToggle toggle{{starter, stopper, control, update}};

    /// Mutes, waits and cuts, as the services loop does.
    // uses-cert: stamp GOLD 64BF-3D6A-D180-BB12
    void runTheStop()
    {
        quiet.tick(kSettled);
        quiet.tick(kSettled + power::kQuietSettle);
    }
};

}  // namespace

// uses-cert: stamp GOLD E06F-141F-7CD7-A846
TEST(ButtonTouch, OnThenOffLeavesThePreferenceAsAPersonWould)
{
    TouchRig rig;
    rig.control.log = &rig.log;

    EXPECT_EQ(rig.toggle.onTap(kAsked), ToggleOutcome::TurnedOn);
    rig.starter.tick(kSettled);
    EXPECT_TRUE(rig.listening());

    EXPECT_EQ(rig.toggle.onTap(kSettled), ToggleOutcome::TurnedOff);
    rig.runTheStop();

    EXPECT_EQ(rig.log, (std::vector<std::string>{"mute", "off"}));
    EXPECT_FALSE(rig.listening());
    EXPECT_EQ(rig.preference.source, platform::CommandSource::Button);
}

// uses-cert: stamp GOLD E0AF-329F-BD07-CDF7
TEST(ButtonTouch, BeforeARestartNothingSwitchesOn)
{
    TouchRig rig;
    rig.restart.value = core::RestartPending::Yes;

    EXPECT_EQ(rig.toggle.onTap(kAsked), ToggleOutcome::RefusedRestart);

    EXPECT_EQ(rig.control.ons, 0);
    EXPECT_EQ(rig.preference.writes, 0);
}
