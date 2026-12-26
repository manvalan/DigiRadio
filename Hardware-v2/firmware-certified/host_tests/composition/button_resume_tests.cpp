// uses-cert: stamp-file GOLD FAC0-43C3-E4F5-E9E9
/// @file
/// Host tests of the radio switched off and on again with the button: the
/// real starter, stopper, sleep timer, source selector and resume, wired
/// as main/ wires them.

#include <gtest/gtest.h>

#include "button_rig.hpp"

namespace {

using button::ToggleOutcome;
using button_rig_test::ButtonRig;
using button_rig_test::SleepButtonRig;
using button_rig_test::kBack;
using button_rig_test::kCut;
using listen_test::kSettled;

}  // namespace

// uses-cert: stamp GOLD C0C6-8DF8-F584-1251
TEST(ButtonResume, OffThenOnBringsTheSavedStateBackAudible)
{
    ButtonRig rig;
    rig.playing();
    rig.touchOff();
    EXPECT_EQ(rig.control.state(kCut).state, power::AnalogState::Off);
    EXPECT_FALSE(rig.ledger.held());
    rig.forgetCalls();

    ASSERT_EQ(rig.toggle.onTap(kCut), ToggleOutcome::TurnedOn);
    rig.loop(kBack);

    EXPECT_EQ(rig.control.state(kBack).state, power::AnalogState::On);
    EXPECT_FALSE(rig.ledger.held());
    EXPECT_EQ(rig.preference.value, power::AutoPreference::On);
    rig.expectSavedStateBack();
    EXPECT_TRUE(rig.audible());
}

// uses-cert: stamp GOLD F4B2-09A5-684F-4699
TEST(ButtonResume, ATouchOffStopsTheSleepTimer)
{
    SleepButtonRig rig;
    rig.asleepSoon();

    rig.touchOff();
    rig.sleep.tick(kCut);

    EXPECT_EQ(rig.desk.status().phase, svc::SleepPhase::Idle);
    ASSERT_EQ(rig.toggle.onTap(kCut), ToggleOutcome::TurnedOn);
    rig.loop(kBack);
    rig.sleep.tick(kBack + svc_test::kTwoMinutesMs);
    rig.quiet.tick(kBack + svc_test::kTwoMinutesMs + power::kQuietSettle);
    EXPECT_EQ(rig.control.state(kBack).state, power::AnalogState::On);
    EXPECT_EQ(rig.preference.value, power::AutoPreference::On);
}
