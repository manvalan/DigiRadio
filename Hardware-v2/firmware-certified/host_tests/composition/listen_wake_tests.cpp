// uses-cert: stamp-file GOLD CCA8-5224-630E-B849
/// @file
/// Host tests of step 6 of the wake of an alarm through the starter: the
/// refusals a play has, the stop of a person that wins, and what is lifted,
/// kept and never written (sveglie-timer-ora.md, condition 11).

#include <gtest/gtest.h>

#include "listen_rig.hpp"
#include "svc/station_constants.hpp"

namespace {

using listen_test::kAsked;
using listen_test::kSettled;
using listen_test::ListenRig;
using svc::WakeRefusal;

/// The station of the radio before the alarm.
const svc::TuneTarget kBefore{svc::kFmMin};
/// The station of the alarm.
const svc::TuneTarget kAlarm{svc::kFmMax};

/// A radio on and listening, with the play's preference already written,
/// then held in standby as a finished stop leaves it.
// uses-cert: stamp GOLD 7F26-2409-BC14-58CD
void standingBy(ListenRig& rig)
{
    ASSERT_TRUE(rig.play(kBefore));
    rig.starter.tick(kSettled);
    rig.asleep.hold();
    rig.preference.writes = 0;
}

/// A refused wake: that refusal, the standby still held, the station of
/// before kept.
// uses-cert: stamp GOLD 7D16-7D3A-2137-B791
void expectRefused(ListenRig& rig, WakeRefusal refusal)
{
    const auto woke = rig.starter.wake(kAlarm, kSettled);

    ASSERT_FALSE(woke.has_value());
    EXPECT_EQ(woke.error(), refusal);
    EXPECT_TRUE(rig.asleep.held);
    EXPECT_EQ(rig.memory.station(), kBefore);
}

}  // namespace

// uses-cert: stamp GOLD E335-1202-C5BB-997E
TEST(ListenWake, LiftsTheStandbyAndKeepsTheStationOfTheAlarm)
{
    ListenRig rig;
    standingBy(rig);

    ASSERT_TRUE(rig.starter.wake(kAlarm, kSettled));

    EXPECT_FALSE(rig.asleep.held);
    EXPECT_EQ(rig.memory.station(), kAlarm);
}

// uses-cert: stamp GOLD C664-AAE7-97B3-24EE
TEST(ListenWake, TheBeepKeepsTheStationOfBefore)
{
    ListenRig rig;
    standingBy(rig);

    ASSERT_TRUE(rig.starter.wake(std::nullopt, kSettled));

    EXPECT_FALSE(rig.asleep.held);
    EXPECT_EQ(rig.memory.station(), kBefore);
}

// uses-cert: stamp GOLD 2767-8C9C-6E09-90A6
TEST(ListenWake, WritesNoPreferenceAndSwitchesNothingOn)
{
    ListenRig rig;
    const int ons = rig.control.ons;

    ASSERT_TRUE(rig.starter.wake(kAlarm, kAsked));
    rig.starter.tick(kSettled);

    EXPECT_EQ(rig.control.ons, ons);
    EXPECT_EQ(rig.preference.writes, 0);
    EXPECT_FALSE(rig.listening());
}

// uses-cert: stamp GOLD AA2C-0C64-C04B-CF41
TEST(ListenWake, RefusesWhileARestartIsPending)
{
    ListenRig rig;
    standingBy(rig);
    rig.restart.value = core::RestartPending::Yes;

    expectRefused(rig, WakeRefusal::Restarting);
}

/// The cut that failed leaves the domain on, as in PR 318: the alarm must
/// not reopen it either.
// uses-cert: stamp GOLD B497-56A7-3999-81E8
TEST(ListenWake, RefusesOnACriticalBatteryWithTheDomainOn)
{
    ListenRig rig;
    standingBy(rig);
    rig.domain.battery.note(power::BatteryState::Critical);

    expectRefused(rig, WakeRefusal::BatteryCritical);
}

/// A restart comes first, as in start.
// uses-cert: stamp GOLD 1562-531C-48E1-4ED5
TEST(ListenWake, ARestartIsToldBeforeACriticalBattery)
{
    ListenRig rig;
    standingBy(rig);
    rig.restart.value = core::RestartPending::Yes;
    rig.domain.battery.note(power::BatteryState::Critical);

    expectRefused(rig, WakeRefusal::Restarting);
}

/// The person stopping now made the last request: the alarm stays silent
/// and the switch-off goes on.
// uses-cert: stamp GOLD 5BB2-AAC5-601A-F36A
TEST(ListenWake, APersonStoppingWins)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kBefore));
    rig.starter.tick(kSettled);
    ASSERT_EQ(rig.stopper.stop(commands::Channel::Http, kSettled),
              api::ListenStopped::Stopping);

    const auto woke = rig.starter.wake(kAlarm, kSettled);

    ASSERT_FALSE(woke.has_value());
    EXPECT_EQ(woke.error(), WakeRefusal::Stopping);
    EXPECT_TRUE(rig.quiet.stopping());
    EXPECT_TRUE(rig.held.held);
    EXPECT_EQ(rig.memory.station(), kBefore);
}
