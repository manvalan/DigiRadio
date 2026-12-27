// uses-cert: stamp-file GOLD 10A8-F62C-AD2E-A0B2
/// @file
/// Host tests of the closing of an alarm, of its failure after the wake and
/// of a person who takes the sound over.

#include <gtest/gtest.h>

#include <algorithm>

#include "alarm_wake_rig.hpp"
#include "svc/alarm_wake_constants.hpp"

namespace {

using alarm_test::Calls;
using alarm_test::WakeRig;
using alarm_test::kEnoughRounds;
using Outcome = svc::AlarmOutcome;

/// Rings the alarm, then forgets what was asked to ring it.
// uses-cert: stamp GOLD EB3E-3E4E-FFA4-25CA
void ring(WakeRig& rig)
{
    rig.begin();
    rig.rounds(kEnoughRounds);
    rig.log.clear();
}

/// Ends the alarm and runs its closing.
// uses-cert: stamp GOLD 47FC-D6AC-1E36-1CA0
void close(WakeRig& rig)
{
    rig.sequence.close(rig.now);
    rig.rounds(kEnoughRounds);
}

/// Ends the alarm and stops half way: the standby is written, the rest of
/// the closing is not.
// uses-cert: stamp GOLD B97E-B9D4-B621-2294
void closeHalfWay(WakeRig& rig)
{
    rig.sequence.close(rig.now);
    rig.round();
    rig.log.clear();
}

}  // namespace

/// The radio was off: standby and supply off; the volume of a radio that
/// goes off is not set back.
// uses-cert: stamp GOLD 35DB-35A7-12A5-31FB
TEST(AlarmWakeClosing, GivesBackARadioItPowered)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    close(rig);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "supply.release"}));
    rig.round();
    EXPECT_EQ(rig.seen, svc::WakeProgress::Idle);
}

/// The radio was on: it is never switched off.
// uses-cert: stamp GOLD 45ED-E604-ADE7-EC2A
TEST(AlarmWakeClosing, LeavesOnARadioThatWasOn)
{
    WakeRig rig;
    ring(rig);
    close(rig);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "volume -20"}));
}

/// One call for each round.
// uses-cert: stamp GOLD 4339-E065-D82C-E09E
TEST(AlarmWakeClosing, MakesOneCallEachRound)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    rig.sequence.close(rig.now);
    rig.round();
    EXPECT_EQ(rig.seen, svc::WakeProgress::Closing);
    EXPECT_EQ(rig.log.size(), 1U);
}

/// A radio that goes off is given back at the first round after the
/// standby, even if no volume could be set.
// uses-cert: stamp GOLD 2167-9645-0707-763F
TEST(AlarmWakeClosing, GivesBackTheSupplyRightAfterTheStandby)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    rig.output.volumeFailure = svc::VolumeError::Failed;
    rig.sequence.close(rig.now);
    rig.rounds(2);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "supply.release"}));
    EXPECT_EQ(rig.seen, svc::WakeProgress::Idle);
}

/// A switch-off that fails is asked again: the radio the alarm powered
/// does not stay on.
// uses-cert: stamp GOLD D11B-D01E-1CEA-8954
TEST(AlarmWakeClosing, AFailedReleaseIsAskedAgain)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    rig.supply.releaseFailures = 1;
    close(rig);
    EXPECT_EQ(std::ranges::count(rig.log, "supply.release"), 2);
    EXPECT_EQ(rig.supply.power, svc::WakeSupplyState::Off);
}

/// A radio that stays on has its chosen volume asked until the budget ends.
// uses-cert: stamp GOLD 54AE-F1C3-0A55-1ED0
TEST(AlarmWakeClosing, KeepsAskingTheVolumeOfARadioThatStaysOn)
{
    WakeRig rig;
    ring(rig);
    rig.output.volumeFailure = svc::VolumeError::Failed;
    close(rig);
    EXPECT_EQ(rig.seen, svc::WakeProgress::Closing);
    EXPECT_GT(std::ranges::count(rig.log, "volume -20"), 1);
    rig.after(svc::kAlarmWakeBudget);
    EXPECT_EQ(rig.seen, svc::WakeProgress::Idle);
}

/// A select that keeps failing ends at the budget: the alarm woke a radio
/// that was off, so it closes it all.
// uses-cert: stamp GOLD BBD7-4359-E1AC-F99E
TEST(AlarmWakeClosing, ClosesAfterASelectThatKeepsFailing)
{
    WakeRig rig;
    rig.switchedOff();
    rig.radio.selectFailure = svc::SourceError::RouteFailed;
    ring(rig);
    rig.after(svc::kAlarmWakeBudget);
    EXPECT_EQ(rig.outcomes(), alarm_test::only(Outcome::AudioFailed));
    EXPECT_EQ(rig.log.back(), "supply.release");
}

/// The radio was in standby with the supply on: a failure after the wake
/// puts it back in standby.
// uses-cert: stamp GOLD C9D0-C70F-60A5-CD14
TEST(AlarmWakeClosing, ReturnsToTheStandbyItWoke)
{
    WakeRig rig;
    rig.sound.held.insert(svc::WakeHold::Standby);
    rig.radio.tuneFailure = svc::TuneError::Rejected;
    rig.radio.selectFailure = svc::SourceError::RouteFailed;
    rig.sequence.begin(alarm_test::dueAlarm(std::nullopt), rig.now);
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.outcomes(), alarm_test::only(Outcome::TuneFailed));
    EXPECT_EQ(rig.log, (Calls{"ramp.cancel", "volume -45", "wake",
                              "select beep", "standby.enter",
                              "volume -20"}));
}

/// The radio was playing: a failure after the wake does not silence it.
// uses-cert: stamp GOLD A834-D012-EFE4-4574
TEST(AlarmWakeClosing, KeepsPlayingARadioThatWasPlaying)
{
    WakeRig rig;
    rig.radio.selectFailure = svc::SourceError::RouteFailed;
    rig.sequence.begin(alarm_test::dueAlarm(std::nullopt), rig.now);
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, (Calls{"ramp.cancel", "volume -45", "wake",
                              "select beep", "volume -20"}));
}

/// A person takes the sound half way: nothing more is asked, not even to
/// switch off; the power-on of the alarm is handed over.
// uses-cert: stamp GOLD 056D-B1E0-64AB-383D
TEST(AlarmWakeClosing, ACancelAsksNothing)
{
    WakeRig rig;
    rig.switchedOff();
    rig.begin();
    rig.rounds(2);
    rig.log.clear();
    rig.sequence.cancel();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, Calls{"supply.handOver"});
    EXPECT_TRUE(rig.outcomes().empty());
    rig.round();
    EXPECT_EQ(rig.seen, svc::WakeProgress::Idle);
}

/// After a cancel the next alarm looks again at what is before it.
// uses-cert: stamp GOLD 4FE1-1C8B-1A3A-B6BE
TEST(AlarmWakeClosing, ForgetsWhatWasBeforeAfterACancel)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    rig.sequence.cancel();
    ring(rig);
    close(rig);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "volume -20"}));
}

/// Closing with nothing rung asks only for the standby.
// uses-cert: stamp GOLD E0F2-B9D3-6F4A-8A8A
TEST(AlarmWakeClosing, ClosingBeforeTheWakeRaisesNothing)
{
    WakeRig rig;
    rig.sound.running = false;
    rig.begin();
    rig.rounds(2);
    close(rig);
    EXPECT_EQ(rig.log, Calls{"standby.enter"});
}

/// A second alarm during the closing keeps the power-on of the first: the
/// radio is not powered again and is given back once.
// uses-cert: stamp GOLD 3347-5956-554B-456D
TEST(AlarmWakeClosing, ABeginDuringTheClosingKeepsThePowerOnOfTheFirst)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    closeHalfWay(rig);
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, (Calls{"ramp.cancel", "wake", "select fm", "tune"}));
    rig.log.clear();
    close(rig);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "supply.release"}));
}

/// The radio was playing before the first alarm, whose closing has already
/// written the standby: a second one that fails does not take it for what
/// was before.
// uses-cert: stamp GOLD FC15-DFDF-259A-5432
TEST(AlarmWakeClosing, ABeginDuringTheClosingKeepsWhatWasBeforeTheFirst)
{
    WakeRig rig;
    ring(rig);
    closeHalfWay(rig);
    rig.radio.selectFailure = svc::SourceError::RouteFailed;
    rig.sequence.begin(alarm_test::dueAlarm(std::nullopt), rig.now);
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, (Calls{"ramp.cancel", "wake", "select beep",
                              "volume -20"}));
}

/// Nothing is handed over by an alarm that did not power the radio, nor by
/// a cancel with no alarm left.
// uses-cert: stamp GOLD A106-E0E1-51B2-B951
TEST(AlarmWakeClosing, HandsOverOnlyAPowerOnItStillHolds)
{
    WakeRig rig;
    ring(rig);
    rig.sequence.cancel();
    EXPECT_TRUE(rig.log.empty());
    rig.switchedOff();
    ring(rig);
    close(rig);
    rig.log.clear();
    rig.sequence.cancel();
    EXPECT_TRUE(rig.log.empty());
}

/// A second close during the closing goes on with it: the standby already
/// written is not asked again.
// uses-cert: stamp GOLD F345-F661-B8B4-5159
TEST(AlarmWakeClosing, ACloseDuringTheClosingDoesNotStartItAgain)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    closeHalfWay(rig);
    close(rig);
    EXPECT_EQ(rig.log, Calls{"supply.release"});
}

/// A person takes the sound with the release still to come: it never comes.
// uses-cert: stamp GOLD 267C-F78C-F961-FB00
TEST(AlarmWakeClosing, ACancelDuringTheClosingHandsTheSupplyOver)
{
    WakeRig rig;
    rig.switchedOff();
    ring(rig);
    closeHalfWay(rig);
    rig.sequence.cancel();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, Calls{"supply.handOver"});
}

/// A standby that is not taken leaves the radio audible: the chosen volume
/// is set back all the same, outside the standby the gate takes it.
// uses-cert: stamp GOLD 1EC7-1A19-4874-B371
TEST(AlarmWakeClosing, SetsTheChosenVolumeBackWhenTheStandbyFails)
{
    WakeRig rig;
    ring(rig);
    rig.output.standbyFailure = svc::SourceError::RouteFailed;
    close(rig);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "volume -20"}));
    EXPECT_EQ(rig.seen, svc::WakeProgress::Idle);
}
