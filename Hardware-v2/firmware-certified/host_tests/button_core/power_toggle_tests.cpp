// uses-cert: stamp-file GOLD AFC9-F5A1-8EEC-7634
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
