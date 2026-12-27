// uses-cert: stamp-file GOLD 9651-E976-1FBC-8F8E
/// @file
/// Host tests of the alarm runner: what fires, the alarm that rings and how
/// it ends, each outcome written once.

#include <gtest/gtest.h>

#include <algorithm>
#include <concepts>

#include "alarm_runner_rig.hpp"
#include "svc/alarm_wake_constants.hpp"

namespace {

using namespace alarm_test;
using Outcome = svc::AlarmOutcome;
using Action = svc::AlarmAction;
using Phase = svc::AlarmPhase;

/// What one alarm that rings writes, then that outcome.
// uses-cert: stamp GOLD 96C4-130C-C490-937C
Written rangThen(Outcome outcome)
{
    return {{kFirstId, Outcome::Triggered},
            {kFirstId, Outcome::Started},
            {kFirstId, outcome}};
}

/// Adds an alarm that stays on and rings it, then forgets the calls.
// uses-cert: stamp GOLD 2F8F-E2DC-16AA-7BA6
void ring(RunnerRig& rig)
{
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    rig.log.clear();
}

}  // namespace

// uses-cert: stamp GOLD 7AED-7596-1E22-BC64
TEST(AlarmRunner, RingsTheAlarmThatIsDue)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Started}}));
    EXPECT_EQ(rig.log, (Calls{"ramp.cancel", "volume -45", "wake",
                              "select fm", "tune", "volume -45"}));
    EXPECT_TRUE(rig.runner.underWay());
}

// uses-cert: stamp GOLD E6ED-4648-F70A-7F42
TEST(AlarmRunner, TellsTheSleepToStepAsideOnce)
{
    RunnerRig rig;
    ring(rig);
    EXPECT_EQ(rig.sleep.asked,
              std::vector<svc::SleepRequest>{svc::SleepYield{}});
}

// uses-cert: stamp GOLD 5310-A07C-4D9D-3443
TEST(AlarmRunner, ClimbsToTheVolumeOfTheAlarm)
{
    RunnerRig rig;
    ring(rig);
    EXPECT_EQ(rig.runner.status().phase, Phase::Ramping);
    rig.after(kPastTheFade);
    EXPECT_EQ(rig.log, Calls{"volume -30"});
    EXPECT_EQ(rig.runner.status().phase, Phase::Playing);
}

// uses-cert: stamp GOLD C076-49C8-C760-F9BE
TEST(AlarmRunner, AsksAgainAVolumeThatWasNotTaken)
{
    RunnerRig rig;
    ring(rig);
    rig.output.volumeFailure = svc::VolumeError::Failed;
    rig.after(kPastTheFade);
    EXPECT_GT(std::ranges::count(rig.log, "volume -30"), 1);
    rig.output.volumeFailure.reset();
    rig.ticks();
    rig.log.clear();
    rig.ticks();
    EXPECT_TRUE(rig.log.empty());
}

// uses-cert: stamp GOLD 050B-88BA-1C7F-BB45
TEST(AlarmRunner, CompletesAtItsDurationAndGivesTheRadioBack)
{
    RunnerRig rig;
    rig.switchedOff();
    rig.add(Action::TurnOn, kFirstMinute, kRingsOneMinute);
    rig.ticks();
    rig.after(kPastTheMinute);
    EXPECT_EQ(rig.written(), rangThen(Outcome::Completed));
    EXPECT_EQ(rig.log.back(), "supply.release");
    EXPECT_FALSE(rig.runner.underWay());
}

// uses-cert: stamp GOLD 0738-A83F-FB54-C88C
TEST(AlarmRunner, ABeepWithNoDurationCompletesByItself)
{
    RunnerRig rig;
    rig.radio.tuneFailure = svc::TuneError::Rejected;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    rig.after(kPastTheBeep);
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::BeepFallback},
                       {kFirstId, Outcome::Completed}}));
}

// uses-cert: stamp GOLD 2894-B21A-0AEF-E4E0
TEST(AlarmRunner, StopClosesTheAlarm)
{
    RunnerRig rig;
    ring(rig);
    rig.runner.stop();
    rig.ticks();
    EXPECT_EQ(rig.written(), rangThen(Outcome::Stopped));
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "volume -20"}));
    EXPECT_FALSE(rig.runner.underWay());
}

// uses-cert: stamp GOLD 6D07-2BBF-4BA5-7E44
TEST(AlarmRunner, StopWhileWakingClosesTheAlarm)
{
    RunnerRig rig;
    rig.sound.running = false;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    EXPECT_EQ(rig.runner.status().phase, Phase::Starting);
    rig.runner.stop();
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Stopped}}));
    EXPECT_EQ(rig.log, (Calls{"standby.enter"}));
}

// uses-cert: stamp GOLD E62D-8601-7213-C1AB
TEST(AlarmRunner, StopWithNoAlarmDoesNothing)
{
    RunnerRig rig;
    rig.clock.synced = false;
    rig.runner.stop();
    rig.ticks();
    EXPECT_TRUE(rig.log.empty());
    EXPECT_TRUE(rig.written().empty());
}

// uses-cert: stamp GOLD 5BD9-4595-BA2A-045E
TEST(AlarmRunner, ATakeOverAsksNothingMore)
{
    RunnerRig rig;
    ring(rig);
    rig.runner.userTookOver();
    rig.after(kPastTheFade);
    EXPECT_EQ(rig.written(), rangThen(Outcome::TakenOver));
    EXPECT_TRUE(rig.log.empty());
    EXPECT_FALSE(rig.runner.underWay());
}

/// A person takes a radio the alarm powered: the power-on is handed over,
/// the analog supply stays on.
// uses-cert: stamp GOLD 2968-1AA3-1522-3F08
TEST(AlarmRunner, ATakeOverHandsTheSupplyOverAndLeavesItOn)
{
    RunnerRig rig;
    rig.switchedOff();
    ring(rig);
    rig.runner.userTookOver();
    rig.ticks();
    EXPECT_EQ(rig.log, Calls{"supply.handOver"});
    EXPECT_EQ(rig.supply.power, svc::WakeSupplyState::On);
}

/// After the hand-over neither a stop nor the next alarm and its closing
/// switch the radio off.
// uses-cert: stamp GOLD C6A1-C670-63DC-63BE
TEST(AlarmRunner, NothingAfterATakeOverReleasesTheSupply)
{
    RunnerRig rig;
    rig.switchedOff();
    rig.add(Action::TurnOn, kFirstMinute);
    rig.add(Action::TurnOn, kSecondMinute);
    rig.ticks();
    rig.runner.userTookOver();
    rig.ticks();
    rig.runner.stop();
    rig.ticks();
    rig.later(kOneMinuteOn);
    rig.runner.stop();
    rig.ticks();
    EXPECT_EQ(std::ranges::count(rig.log, "supply.release"), 0);
    EXPECT_EQ(rig.supply.power, svc::WakeSupplyState::On);
}

/// The analog supply going off under a ringing alarm that powered it: the
/// power-on is forgotten, not given back.
// uses-cert: stamp GOLD E50B-899B-2FD3-B122
TEST(AlarmRunner, TheAnalogGoingOffForgetsThePowerOn)
{
    RunnerRig rig;
    rig.switchedOff();
    ring(rig);
    rig.supply.power = svc::WakeSupplyState::Off;
    rig.ticks();
    EXPECT_EQ(rig.log, Calls{"supply.handOver"});
}

// uses-cert: stamp GOLD A73F-73F5-2644-8795
TEST(AlarmRunner, ATakeOverWithNoAlarmLeavesNothingPending)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.runner.userTookOver();
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Started}}));
    EXPECT_TRUE(rig.runner.underWay());
}

// uses-cert: stamp GOLD A9DE-39DB-9F76-A1A8
TEST(AlarmRunner, ATakeOverDropsAClosingStillGoingOn)
{
    RunnerRig rig;
    ring(rig);
    rig.runner.stop();
    rig.tick();
    rig.runner.userTookOver();
    rig.ticks();
    EXPECT_EQ(rig.log, Calls{"standby.enter"});
    EXPECT_EQ(rig.written(), rangThen(Outcome::Stopped));
}

// uses-cert: stamp GOLD A7E3-2B62-BFC3-5269
TEST(AlarmRunner, ASwitchOffWithNoAlarmTakesTheStandby)
{
    RunnerRig rig;
    rig.add(Action::TurnOff, kFirstMinute);
    rig.ticks();
    EXPECT_EQ(rig.log, Calls{"standby.enter"});
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::TurnedOff}}));
    EXPECT_TRUE(rig.sleep.asked.empty());
}

// uses-cert: stamp GOLD 3891-DA36-97A2-D262
TEST(AlarmRunner, ARefusedStandbyIsWrittenAsAFailure)
{
    RunnerRig rig;
    rig.output.standbyFailure = svc::SourceError::RouteFailed;
    rig.add(Action::TurnOff, kFirstMinute);
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::AudioFailed}}));
}

// uses-cert: stamp GOLD F283-253A-C64B-C97A
TEST(AlarmRunner, ASwitchOffClosesTheAlarmThatRings)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.add(Action::TurnOff, kSecondMinute);
    rig.ticks();
    rig.log.clear();
    rig.later(kOneMinuteOn);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "volume -20"}));
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Started},
                       {kSecondId, Outcome::Triggered},
                       {kFirstId, Outcome::Superseded},
                       {kSecondId, Outcome::TurnedOff}}));
    EXPECT_FALSE(rig.runner.underWay());
}

/// A switch-off fires while the alarm before still wakes: the one that
/// never rang is written Superseded, once, like under a new TurnOn.
// uses-cert: stamp GOLD 7C5B-8478-3D25-0A89
TEST(AlarmRunner, ASwitchOffWhileAnAlarmWakesWritesItOnce)
{
    RunnerRig rig;
    rig.sound.running = false;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.add(Action::TurnOff, kSecondMinute);
    rig.ticks();
    rig.later(kOneMinuteOn);
    rig.sound.running = true;
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kSecondId, Outcome::Triggered},
                       {kFirstId, Outcome::Superseded},
                       {kSecondId, Outcome::TurnedOff}}));
    EXPECT_FALSE(rig.runner.underWay());
}

// uses-cert: stamp GOLD FCDC-8C80-1F8B-911E
TEST(AlarmRunner, ANewAlarmSupersedesTheOneThatRings)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.add(Action::TurnOn, kSecondMinute);
    rig.ticks();
    rig.later(kOneMinuteOn);
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Started},
                       {kFirstId, Outcome::Superseded},
                       {kSecondId, Outcome::Triggered},
                       {kSecondId, Outcome::Started}}));
    EXPECT_EQ(rig.sleep.asked.size(), 2U);
}

// uses-cert: stamp GOLD 78F8-17A6-5FEB-1BF2
TEST(AlarmRunner, AmongAlarmsOfOneRoundTheLatestMinuteWins)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kSecondMinute);
    rig.add(Action::TurnOn, kFirstMinute);
    rig.clock.at = rig.clock.at - kOneMinuteOn;
    rig.ticks();
    rig.later(kTwoMinutesOn);
    EXPECT_EQ(rig.written(),
              (Written{{kSecondId, Outcome::Superseded},
                       {kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Started}}));
}

// uses-cert: stamp GOLD BCDC-07CB-E246-BA16
TEST(AlarmRunner, AtTheSameMinuteTheFirstInTheTableWins)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kSecondId, Outcome::Superseded},
                       {kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Started}}));
}

// uses-cert: stamp GOLD 5366-9A54-C7AE-BCF9
TEST(AlarmRunner, TheAnalogGoingOffEndsTheSessionWithNoCommand)
{
    RunnerRig rig;
    ring(rig);
    rig.supply.power = svc::WakeSupplyState::Off;
    rig.after(kPastTheFade);
    EXPECT_EQ(rig.written(), rangThen(Outcome::AnalogOff));
    EXPECT_TRUE(rig.log.empty());
    EXPECT_FALSE(rig.runner.underWay());
}

// uses-cert: stamp GOLD DE3B-AD41-58F1-D4FB
TEST(AlarmRunner, AWakeThatFailsIsOverAndWrittenOnce)
{
    RunnerRig rig;
    rig.sound.level.reset();
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::VolumeUnknown}}));
    EXPECT_FALSE(rig.runner.underWay());
}

// uses-cert: stamp GOLD 007F-9771-1F70-F5F4
TEST(AlarmRunner, ForgetsTheMinutesGoneByWithoutATime)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.clock.at = rig.clock.at - kOneMinuteOn;
    rig.ticks();
    rig.clock.synced = false;
    rig.ticks();
    rig.clock.synced = true;
    rig.later(kTwoMinutesOn);
    EXPECT_TRUE(rig.written().empty());
}

// uses-cert: stamp GOLD 00B2-0F9F-34CB-749F
TEST(AlarmRunner, KeepsCountingTheDurationWithoutATime)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute, kRingsOneMinute);
    rig.ticks();
    rig.clock.synced = false;
    rig.after(kPastTheMinute);
    EXPECT_EQ(rig.written(), rangThen(Outcome::Completed));
}

// uses-cert: stamp GOLD 78AA-C6C1-E5B5-1085
TEST(AlarmRunner, ReadsAgainATableThatCouldNotBeRead)
{
    RunnerRig rig;
    rig.saved.state().readFailure = svc::StoreError::ReadFailed;
    rig.tick();
    EXPECT_EQ(rig.runner.status().store,
              svc::AlarmStoreCondition::NotLoaded);
    rig.saved.state().readFailure.reset();
    rig.tick();
    EXPECT_EQ(rig.runner.status().store, svc::AlarmStoreCondition::Loaded);
}

// uses-cert: stamp GOLD B923-F621-3065-6994
TEST(AlarmRunner, TellsTheNextAlarmAndTheLastFiring)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kSecondMinute);
    rig.tick();
    const auto status = rig.runner.status();
    ASSERT_TRUE(status.next.has_value());
    EXPECT_EQ(status.next->id.value(), kFirstId);
    EXPECT_FALSE(status.last.has_value());
    EXPECT_EQ(status.clock, svc::ClockState::Synced);
    EXPECT_EQ(status.phase, Phase::Idle);
    rig.later(kOneMinuteOn);
    EXPECT_EQ(rig.runner.status().last->outcome, Outcome::Started);
}

// uses-cert: stamp GOLD 15B0-11CD-A0B2-D8FC
TEST(AlarmRunner, TellsItWaitsForTheSupply)
{
    RunnerRig rig;
    rig.switchedOff();
    rig.supply.raised = svc::WakeSupplyState::Settling;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    EXPECT_EQ(rig.runner.status().phase, Phase::WaitingSupply);
    EXPECT_TRUE(rig.runner.underWay());
}

// uses-cert: stamp GOLD 9BA9-8361-2757-42A2
TEST(AlarmRunner, WithoutATimeSaysSoAndHasNoNextAlarm)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.clock.synced = false;
    rig.tick();
    EXPECT_EQ(rig.runner.status().clock, svc::ClockState::NotSynced);
    EXPECT_FALSE(rig.runner.status().next.has_value());
}

/// A person takes the sound while the alarm still wakes: it never rang, and
/// the journal says why, once; the sequence writes no second outcome.
// uses-cert: stamp GOLD 395B-6480-ED63-EF23
TEST(AlarmRunner, ATakeOverWhileWakingIsWrittenOnce)
{
    RunnerRig rig;
    rig.sound.running = false;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    rig.runner.userTookOver();
    rig.ticks();
    rig.after(svc::kAlarmWakeBudget);
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::TakenOver}}));
    EXPECT_FALSE(rig.runner.underWay());
}

/// A second alarm fires while the first still wakes: the first is written
/// Superseded, once, and only the second rings.
// uses-cert: stamp GOLD 97FA-2BB6-1FA6-4E43
TEST(AlarmRunner, ASecondAlarmWhileTheFirstWakesWritesTheFirstOnce)
{
    RunnerRig rig;
    rig.sound.running = false;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.add(Action::TurnOn, kSecondMinute);
    rig.ticks();
    rig.later(kOneMinuteOn);
    rig.sound.running = true;
    rig.ticks();
    EXPECT_EQ(rig.written(),
              (Written{{kFirstId, Outcome::Triggered},
                       {kFirstId, Outcome::Superseded},
                       {kSecondId, Outcome::Triggered},
                       {kSecondId, Outcome::Started}}));
}

/// An alarm that fires while the one before is closing takes over its
/// power-on: one switch-on and one release for the two.
// uses-cert: stamp GOLD 5C8B-E506-23BD-75E4
TEST(AlarmRunner, AnAlarmDuringAClosingPowersAndReleasesOnce)
{
    RunnerRig rig;
    rig.switchedOff();
    rig.add(Action::TurnOn, kFirstMinute);
    rig.add(Action::TurnOn, kSecondMinute);
    rig.ticks();
    rig.runner.stop();
    rig.tick();
    rig.later(kOneMinuteOn);
    rig.runner.stop();
    rig.ticks();
    EXPECT_EQ(std::ranges::count(rig.log, "supply.on"), 1);
    EXPECT_EQ(std::ranges::count(rig.log, "supply.release"), 1);
    EXPECT_EQ(rig.log.back(), "supply.release");
}

/// No port the alarm writes the volume through can record a choice.
static_assert(!std::derived_from<svc::IVolume, svc::IListenerChoice>);
static_assert(!std::derived_from<svc::IChosenVolume, svc::IListenerChoice>);

/// The volume of an alarm never becomes the volume of the listener: through
/// wake, ramp and closing nothing is chosen.
// uses-cert: stamp GOLD 6CE1-848B-1505-4735
TEST(AlarmRunner, NothingIsChosenOnBehalfOfTheListener)
{
    RunnerRig rig;
    rig.add(Action::TurnOn, kFirstMinute);
    rig.ticks();
    rig.after(kPastTheFade);
    rig.runner.stop();
    rig.ticks();
    EXPECT_EQ(std::ranges::count(rig.log, "volume -30"), 1);
    EXPECT_FALSE(std::ranges::any_of(rig.log, [](const std::string& call) {
        return call.starts_with("choice.");
    }));
}
