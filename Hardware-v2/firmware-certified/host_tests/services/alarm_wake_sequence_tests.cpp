// uses-cert: stamp-file GOLD 5903-A127-44B5-E4C3
/// @file
/// Host tests of the order of the wake sequence and of how it ends with
/// sound: the passes 1-7 of the sequence of the alarm from standby.

#include <gtest/gtest.h>

#include <algorithm>

#include "alarm_wake_rig.hpp"
#include "svc/alarm_wake_constants.hpp"
#include "svc/resume_ramp.hpp"

namespace {

using alarm_test::Calls;
using alarm_test::WakeRig;
using alarm_test::kEnoughRounds;
using Outcome = svc::AlarmOutcome;

}  // namespace

/// Passes 1 to 7 in order: supply, ramp cancelled, volume down, wake,
/// source and tune; the standby is never left by the alarm.
// uses-cert: stamp GOLD 2C3D-80EF-9CD8-37C5
TEST(AlarmWakeSequence, AsksThePassesInOrder)
{
    WakeRig rig;
    rig.switchedOff();
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log,
              (Calls{"supply.may", "supply.on", "ramp.cancel", "volume -45",
                     "wake", "select fm", "tune"}));
    EXPECT_EQ(rig.outcomes(), alarm_test::only(Outcome::Started));
}

/// At most one pass for each round.
// uses-cert: stamp GOLD 8641-C7B7-C1EC-F177
TEST(AlarmWakeSequence, DoesAtMostOneCallEachRound)
{
    WakeRig rig;
    rig.switchedOff();
    rig.begin();
    std::size_t most = 0;
    for (int done = 0; done < kEnoughRounds; ++done) {
        const std::size_t before = rig.log.size();
        rig.round();
        const std::size_t asked = rig.log.size() - before;
        most = std::max(most, asked);
    }
    // Pass 1 asks the policy and switches on in the same round.
    EXPECT_EQ(most, 2U);
}

/// It tells when it is waking, when it rings and when it is idle.
// uses-cert: stamp GOLD EFB3-1FAF-02E4-8140
TEST(AlarmWakeSequence, TellsWhereItIs)
{
    WakeRig rig;
    rig.round();
    EXPECT_EQ(rig.seen, svc::WakeProgress::Idle);
    rig.begin();
    rig.round();
    EXPECT_EQ(rig.seen, svc::WakeProgress::Waking);
    rig.rounds(kEnoughRounds);
    rig.round();
    EXPECT_EQ(rig.seen, svc::WakeProgress::Ringing);
}

/// With the supply on the policy is not asked.
// uses-cert: stamp GOLD C1CB-7F08-7245-34E2
TEST(AlarmWakeSequence, WithTheSupplyOnNothingIsPowered)
{
    WakeRig rig;
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, (Calls{"ramp.cancel", "volume -45", "wake",
                              "select fm", "tune"}));
}

/// A volume already at or below the start of the ramp is not written.
// uses-cert: stamp GOLD 811B-8E0C-3B3B-A0D9
TEST(AlarmWakeSequence, LeavesALowVolumeAlone)
{
    WakeRig rig;
    rig.sound.level = alarm_test::kWhisperVolume;
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log,
              (Calls{"ramp.cancel", "wake", "select fm", "tune"}));
}

/// Between the power-on and the wake the volume only goes down and nothing
/// is unmuted.
// uses-cert: stamp GOLD 840B-EEC3-1802-9A36
TEST(AlarmWakeSequence, NothingOpensBeforeTheWake)
{
    WakeRig rig;
    rig.switchedOff();
    rig.begin();
    rig.rounds(kEnoughRounds);
    const auto wake = std::ranges::find(rig.log, "wake");
    const Calls before{rig.log.begin(), wake};
    EXPECT_EQ(before, (Calls{"supply.may", "supply.on", "ramp.cancel",
                             "volume -45"}));
}

/// The climb of the resume, cancelled at pass 4, writes nothing after the
/// wake.
// uses-cert: stamp GOLD FEDF-3230-C66B-74B3
TEST(AlarmWakeSequence, TheResumeClimbDoesNotWriteAfterTheWake)
{
    WakeRig rig;
    svc::ResumeRamp climb{rig.output};
    climb.start(alarm_test::kLoudVolume);
    svc::WakeSequence sequence{{{rig.supply, rig.sound},
                                {rig.output, rig.output, rig.output, climb,
                                 rig.output},
                                {rig.radio, rig.radio, rig.stations},
                                rig.journal}};
    sequence.begin(alarm_test::dueAlarm(std::nullopt), rig.now);
    for (int done = 0; done < kEnoughRounds; ++done) {
        static_cast<void>(sequence.advance(rig.now));
    }
    const std::size_t asked = rig.log.size();
    climb.tick(rig.now);
    climb.tick(rig.now);
    EXPECT_EQ(rig.log.size(), asked);
}

/// No station: the beep, with no tuning.
// uses-cert: stamp GOLD C805-0A6F-C90E-1C7D
TEST(AlarmWakeSequence, RingsTheBeepWithoutAStation)
{
    WakeRig rig;
    rig.sequence.begin(alarm_test::dueAlarm(std::nullopt), rig.now);
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, (Calls{"ramp.cancel", "volume -45", "wake",
                              "select beep"}));
    EXPECT_EQ(rig.outcomes(), alarm_test::only(Outcome::BeepFallback));
}

/// A station no longer stored: the beep, told apart.
// uses-cert: stamp GOLD B47A-7EF0-9387-A792
TEST(AlarmWakeSequence, RingsTheBeepForAStationGone)
{
    WakeRig rig;
    rig.sequence.begin(alarm_test::dueAlarm(alarm_test::kGoneFmKhz),
                       rig.now);
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log.back(), "select beep");
    EXPECT_EQ(rig.outcomes(), alarm_test::only(Outcome::StationGone));
}

/// A list that was not read does not make a station gone.
// uses-cert: stamp GOLD 9B83-B5D0-05B9-AEF8
TEST(AlarmWakeSequence, TunesWhenTheListIsNotRead)
{
    WakeRig rig;
    rig.stations.saved = svc::StationListCondition::NotLoaded;
    rig.stations.stations.clear();
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log.back(), "tune");
}

/// A station that is rejected gives way to the beep.
// uses-cert: stamp GOLD 21DB-5E81-8E6A-E330
TEST(AlarmWakeSequence, RingsTheBeepWhenTheTuningIsRejected)
{
    WakeRig rig;
    rig.radio.tuneFailure = svc::TuneError::Rejected;
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log.back(), "select beep");
    EXPECT_EQ(rig.outcomes(), alarm_test::only(Outcome::BeepFallback));
}

/// A tuner not ready is asked again, then gives way to the beep.
// uses-cert: stamp GOLD 8846-2DF3-1DFE-B0B6
TEST(AlarmWakeSequence, WaitsForTheTunerThenRingsTheBeep)
{
    WakeRig rig;
    rig.radio.tuneFailure = svc::TuneError::NotReady;
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_TRUE(rig.outcomes().empty());
    rig.after(svc::kAlarmTuneWait);
    EXPECT_EQ(rig.log.back(), "select beep");
    EXPECT_EQ(rig.outcomes(), alarm_test::only(Outcome::BeepFallback));
}

/// The route waits while anything holds the sound.
// uses-cert: stamp GOLD 163B-B922-A3EC-B752
TEST(AlarmWakeSequence, SelectsOnlyWithNoHold)
{
    WakeRig rig;
    rig.begin();
    while (std::ranges::count(rig.log, "wake") == 0) {
        rig.round();
    }
    rig.sound.held.insert(svc::WakeHold::DspDownload);
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log.back(), "wake");
    rig.sound.held.clear();
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log.back(), "tune");
}

/// A second alarm over the first keeps what was before the first, so the
/// radio it powered is still given back.
// uses-cert: stamp GOLD 0D58-088A-FA12-5D45
TEST(AlarmWakeSequence, ASecondAlarmKeepsWhatWasBeforeTheFirst)
{
    WakeRig rig;
    rig.switchedOff();
    rig.begin();
    rig.rounds(kEnoughRounds);
    rig.begin();
    rig.rounds(kEnoughRounds);
    rig.log.clear();
    rig.sequence.close(rig.now);
    rig.rounds(kEnoughRounds);
    EXPECT_EQ(rig.log, (Calls{"standby.enter", "volume -20",
                              "supply.release"}));
}
