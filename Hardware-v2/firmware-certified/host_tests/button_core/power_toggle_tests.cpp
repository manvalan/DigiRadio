// uses-cert: stamp-file GOLD 6EDF-8C2C-CD10-7FC5
/// @file
/// Host tests of the touch: which way it goes, what it asks, when it is
/// dropped or refused.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "button_test_constants.hpp"
#include "toggle_fakes.hpp"

using button::ToggleOutcome;
using button_test::ToggleRig;
using platform::PlatformError;

namespace {

/// When the touch comes.
constexpr core::Instant<core::ms> kTouched{
    core::Delay<core::ms>{button_test::kPressAtMs}};

/// The calls of a touch.
using Calls = std::vector<std::string>;

}  // namespace

// uses-cert: stamp GOLD C63A-C2A8-DB87-1056
TEST(PowerToggle, WithTheDomainOnItOnlyAsksTheStopOfAPerson)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::TurnedOff);

    EXPECT_EQ(rig.log, Calls{"stop"});
    EXPECT_EQ(rig.stop.asked, commands::Channel::Button);
    EXPECT_EQ(rig.stop.at, kTouched);
    EXPECT_EQ(rig.domain.switches, 0);
}

// uses-cert: stamp GOLD 81CC-8A97-7663-A043
TEST(PowerToggle, WithTheDomainOffItOnlyAsksTheStartOfTheLastStation)
{
    ToggleRig rig;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::TurnedOn);

    EXPECT_EQ(rig.log, Calls{"start"});
    EXPECT_EQ(rig.start.asked, commands::Channel::Button);
    EXPECT_EQ(rig.start.at, kTouched);
    EXPECT_EQ(rig.domain.switches, 0);
}

// uses-cert: stamp GOLD 1031-149A-D2C5-ABAA
TEST(PowerToggle, WhileTheDomainSettlesItAsksTheStart)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::Settling;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::TurnedOn);

    EXPECT_EQ(rig.log, Calls{"start"});
}

// uses-cert: stamp GOLD 96B8-1BA2-161C-62F7
TEST(PowerToggle, WhileStoppingTheTouchAsksTheStartNotTheStopAgain)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.listening.stands = power::ListeningState::Stopping;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::TurnedOn);

    EXPECT_EQ(rig.log, Calls{"start"});
    EXPECT_EQ(rig.start.asked, commands::Channel::Button);
    EXPECT_EQ(rig.start.at, kTouched);
}

// uses-cert: stamp GOLD 116B-4978-9A81-848A
TEST(PowerToggle, DuringAnUpdateTheTouchIsDropped)
{
    ToggleRig rig;
    rig.update.receiving = true;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedOta);
    rig.domain.now = power::AnalogState::On;
    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedOta);

    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD 50EE-4CC0-245F-718E
TEST(PowerToggle, ARefusalForARestartIsSaid)
{
    ToggleRig rig;
    rig.start.answer = std::unexpected(PlatformError::RestartPending);
    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedRestart);

    rig.domain.now = power::AnalogState::On;
    rig.stop.answer = std::unexpected(PlatformError::RestartPending);
    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedRestart);
}

// uses-cert: stamp GOLD 4361-66B7-A092-A7C8
TEST(PowerToggle, ARefusalForAnUpdateLockIsSaid)
{
    ToggleRig rig;
    rig.start.answer = std::unexpected(PlatformError::OtaInProgress);

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedOta);
}

// uses-cert: stamp GOLD CFEB-8873-3901-9DA4
TEST(PowerToggle, ACriticalBatteryIsSaid)
{
    ToggleRig rig;
    rig.start.answer = std::unexpected(PlatformError::BatteryCritical);

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedBattery);
}

// uses-cert: stamp GOLD 724D-373C-1511-48F4
TEST(PowerToggle, AnyOtherRefusalFails)
{
    ToggleRig rig;
    rig.start.answer = std::unexpected(PlatformError::Denied);
    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::Failed);

    rig.domain.now = power::AnalogState::On;
    rig.stop.answer = std::unexpected(PlatformError::Denied);
    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::Failed);
}

// uses-cert: stamp GOLD B904-266A-D604-464A
TEST(PowerToggle, AStopThatFindsItOffIsStillAnOff)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.stop.answer = api::ListenStopped::AlreadyOff;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::TurnedOff);
}

/// A radio the app put in standby is silent by a person's choice: the
/// touch makes it play, it does not switch it off.
// uses-cert: stamp GOLD D481-571F-06C1-A95A
TEST(PowerToggle, WithTheRadioInStandbyItWakesAndPlays)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.listening.stands = power::ListeningState::Idle;
    rig.listening.holding = true;
    rig.start.answer = api::ListenStart::AlreadyOn;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::Woke);

    EXPECT_EQ(rig.log, (Calls{"start", "wake"}));
    EXPECT_EQ(rig.start.asked, commands::Channel::Button);
}

/// A wake the selector refuses is said and nothing else is asked.
// uses-cert: stamp GOLD D03C-CA41-5501-B24D
TEST(PowerToggle, AWakeThatFailsIsSaidAndStopsThere)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.listening.holding = true;
    rig.listening.answer = std::unexpected(button::WakeRefusal::Failed);

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::Failed);

    EXPECT_EQ(rig.log, (Calls{"start", "wake"}));
}

/// A sound held by a cut that did not finish keeps the standby, and the
/// touch says so rather than a failure.
// uses-cert: stamp GOLD 7B35-15E8-D0E9-23A5
TEST(PowerToggle, ASoundHeldByAnUnfinishedCutIsSaidAsHeld)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.listening.holding = true;
    rig.listening.answer = std::unexpected(button::WakeRefusal::SoundHeld);

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedHeld);

    EXPECT_EQ(rig.log, (Calls{"start", "wake"}));
}

/// A restart that refuses the start keeps the standby: the radio stays
/// silent until it reboots.
// uses-cert: stamp GOLD E0B0-5321-DF79-F2AA
TEST(PowerToggle, BeforeARestartTheStandbyIsNotLeft)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.listening.holding = true;
    rig.start.answer = std::unexpected(PlatformError::RestartPending);

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedRestart);

    EXPECT_EQ(rig.log, Calls{"start"});
}

/// The mute of a stop holds the standby too: a touch then is the start
/// that ends the stop, not a wake.
// uses-cert: stamp GOLD 1773-B6A7-01E2-69A7
TEST(PowerToggle, TheMuteOfAStopIsNotTheStandbyOfTheApp)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.listening.stands = power::ListeningState::Stopping;
    rig.listening.holding = true;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::TurnedOn);

    EXPECT_EQ(rig.log, Calls{"start"});
}

/// During an update the standby is not left either.
// uses-cert: stamp GOLD B73A-EAB1-49B7-36BE
TEST(PowerToggle, DuringAnUpdateTheStandbyStays)
{
    ToggleRig rig;
    rig.domain.now = power::AnalogState::On;
    rig.listening.holding = true;
    rig.update.receiving = true;

    EXPECT_EQ(rig.toggle.onTap(kTouched), ToggleOutcome::RefusedOta);

    EXPECT_TRUE(rig.log.empty());
}
