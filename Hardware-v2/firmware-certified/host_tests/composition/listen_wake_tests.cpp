// uses-cert: stamp-file GOLD 2029-9001-DDCB-665F
/// @file
/// Host tests of step 6 of the wake of an alarm through the starter: the
/// refusals a play has, the stop of a person that wins, and what is lifted,
/// and never written (sveglie-timer-ora.md, condition 11).

#include <gtest/gtest.h>

#include "listen_rig.hpp"
#include "svc/station_constants.hpp"

namespace {

using listen_test::kSettled;
using listen_test::ListenRig;
using svc::WakeRefusal;

/// The station of the radio before the alarm.
const svc::TuneTarget kBefore{svc::kFmMin};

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
// uses-cert: stamp GOLD 028C-0472-D596-3ABA
void expectRefused(ListenRig& rig, WakeRefusal refusal)
{
    const auto woke = rig.starter.wake();

    ASSERT_FALSE(woke.has_value());
    EXPECT_EQ(woke.error(), refusal);
    EXPECT_TRUE(rig.asleep.held);
    EXPECT_EQ(rig.memory.station(), kBefore);
}

}  // namespace

/// The station of the alarm is tuned by its sequence: the choice saved for
/// the person stays, with no write at each alarm.
// uses-cert: stamp GOLD 4BB0-4C0A-1D9C-2136
TEST(ListenWake, LiftsTheStandbyAndRecordsNoStation)
{
    ListenRig rig;
    standingBy(rig);
    const auto writes = rig.memory.store.state().writes;

    ASSERT_TRUE(rig.starter.wake());

    EXPECT_FALSE(rig.asleep.held);
    EXPECT_EQ(rig.memory.station(), kBefore);
    EXPECT_EQ(rig.memory.store.state().writes, writes);
}

// uses-cert: stamp GOLD 8CA8-09C8-6269-46CF
TEST(ListenWake, WritesNoPreferenceAndSwitchesNothingOn)
{
    ListenRig rig;
    const int ons = rig.control.ons;

    ASSERT_TRUE(rig.starter.wake());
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
// uses-cert: stamp GOLD E019-E4B3-4FD2-313A
TEST(ListenWake, APersonStoppingWins)
{
    ListenRig rig;
    ASSERT_TRUE(rig.play(kBefore));
    rig.starter.tick(kSettled);
    ASSERT_EQ(rig.stopper.stop(commands::Channel::Http, kSettled),
              api::ListenStopped::Stopping);

    const auto woke = rig.starter.wake();

    ASSERT_FALSE(woke.has_value());
    EXPECT_EQ(woke.error(), WakeRefusal::Stopping);
    EXPECT_TRUE(rig.quiet.stopping());
    EXPECT_TRUE(rig.held.held);
    EXPECT_EQ(rig.memory.station(), kBefore);
}
