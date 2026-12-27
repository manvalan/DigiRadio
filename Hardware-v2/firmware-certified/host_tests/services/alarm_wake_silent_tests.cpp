// uses-cert: stamp-file GOLD F581-7781-ED6D-AB06
/// @file
/// Host tests of every way out of the wake sequence with no sound: each one
/// writes its outcome once, and a radio the alarm powered on goes off again
/// while one already on stays on.

#include <gtest/gtest.h>

#include <algorithm>

#include "alarm_wake_rig.hpp"
#include "svc/alarm_wake_constants.hpp"

namespace {

using alarm_test::Calls;
using alarm_test::WakeRig;
using alarm_test::kEnoughRounds;
using Outcome = svc::AlarmOutcome;

/// The times the call is in the log.
// uses-cert: stamp GOLD A9F9-8470-6353-078C
std::ptrdiff_t times(const WakeRig& rig, const std::string& call)
{
    return std::ranges::count(rig.log, call);
}

/// What holds for every silent way out: one record, no wake that sounds.
// uses-cert: stamp GOLD E672-536E-3426-8A99
void expectSilent(const WakeRig& rig, Outcome outcome)
{
    EXPECT_EQ(rig.outcomes(), alarm_test::only(outcome));
    EXPECT_EQ(times(rig, "select fm") + times(rig, "select beep"), 0);
    EXPECT_EQ(times(rig, "tune") + times(rig, "standby.leave"), 0);
}

/// The alarm powered the radio on: the token is given back.
// uses-cert: stamp GOLD 5A8D-D1A0-5000-2104
void expectGivenBack(const WakeRig& rig)
{
    EXPECT_EQ(times(rig, "supply.release"), 1);
    EXPECT_EQ(rig.supply.power, svc::WakeSupplyState::Off);
}

/// The radio was on already: it stays on.
// uses-cert: stamp GOLD 7CD4-08C0-E077-444F
void expectStillOn(const WakeRig& rig)
{
    EXPECT_EQ(times(rig, "supply.release"), 0);
    EXPECT_EQ(rig.supply.power, svc::WakeSupplyState::On);
}

/// Pass 3 runs out of time with the radio off or on.
// uses-cert: stamp GOLD 02D6-149D-C947-9E3B
void stallTheProgram(WakeRig& rig)
{
    rig.sound.running = false;
    rig.begin();
    rig.rounds(kEnoughRounds);
    EXPECT_TRUE(rig.outcomes().empty());
    rig.after(svc::kAlarmDspWait);
}

}  // namespace

/// Pass 1: forbidden, nothing is switched on.
// uses-cert: stamp GOLD D395-5904-C785-CCC9
TEST(AlarmWakeSilent, AForbiddenPowerOnSwitchesNothing)
{
    WakeRig rig;
    rig.switchedOff();
    rig.supply.refusal = svc::WakeSupplyRefusal::Forbidden;
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::AnalogOff);
    EXPECT_EQ(rig.log, Calls{"supply.may"});
}

/// Pass 1: an update says why.
// uses-cert: stamp GOLD C097-A61B-C54C-169D
TEST(AlarmWakeSilent, AnUpdateRefusingThePowerOnIsToldApart)
{
    WakeRig rig;
    rig.switchedOff();
    rig.supply.refusal = svc::WakeSupplyRefusal::Updating;
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::SkippedBusy);
    EXPECT_EQ(rig.log, Calls{"supply.may"});
}

/// Pass 2: the supply refuses to switch.
// uses-cert: stamp GOLD EE82-018C-8517-9F02
TEST(AlarmWakeSilent, ASupplyThatDoesNotSwitch)
{
    WakeRig rig;
    rig.switchedOff();
    rig.supply.powerFailure = svc::WakeSupplyError::Failed;
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::SupplyFailed);
    EXPECT_EQ(times(rig, "supply.release"), 0);
}

/// Pass 2: it never comes up; what was asked is given back.
// uses-cert: stamp GOLD 5BB1-F8AA-CE3A-0741
TEST(AlarmWakeSilent, ASupplyThatNeverSettles)
{
    WakeRig rig;
    rig.switchedOff();
    rig.supply.raised = svc::WakeSupplyState::Settling;
    rig.begin();
    rig.rounds(kEnoughRounds);
    rig.after(svc::kAlarmSupplyWait);
    expectSilent(rig, Outcome::SupplyFailed);
    expectGivenBack(rig);
}

/// The supply goes while the program is waited for.
// uses-cert: stamp GOLD 8AAB-1510-3F0B-FB19
TEST(AlarmWakeSilent, ASupplyThatGoesAway)
{
    WakeRig rig;
    rig.sound.running = false;
    rig.begin();
    rig.rounds(2);
    rig.supply.power = svc::WakeSupplyState::Off;
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::AnalogOff);
}

/// Pass 3 expired: no wake; what the alarm powered goes off.
// uses-cert: stamp GOLD D409-5F3A-7C4E-F5CB
TEST(AlarmWakeSilent, AProgramThatNeverRunsFromOff)
{
    WakeRig rig;
    rig.switchedOff();
    stallTheProgram(rig);
    expectSilent(rig, Outcome::Timeout);
    EXPECT_EQ(times(rig, "wake"), 0);
    expectGivenBack(rig);
}

/// Pass 3 expired with the radio on already.
// uses-cert: stamp GOLD 117E-2E50-EF42-7F57
TEST(AlarmWakeSilent, AProgramThatNeverRunsWithTheRadioOn)
{
    WakeRig rig;
    stallTheProgram(rig);
    expectSilent(rig, Outcome::Timeout);
    expectStillOn(rig);
}

/// A download or a sleep fade under way is waited for.
// uses-cert: stamp GOLD 30AA-6B33-9FEE-83DF
TEST(AlarmWakeSilent, ADownloadOrAFadeIsWaitedFor)
{
    for (const auto hold :
         {svc::WakeHold::DspDownload, svc::WakeHold::SleepFade}) {
        WakeRig rig;
        rig.sound.held.insert(hold);
        rig.begin();
        rig.rounds(kEnoughRounds);
        EXPECT_TRUE(rig.log.empty());
        rig.sound.held.clear();
        rig.rounds(kEnoughRounds);
        EXPECT_EQ(times(rig, "wake"), 1);
    }
}

/// Pass 5: unknown volume, no wake; what the alarm powered goes off.
// uses-cert: stamp GOLD A6B1-BFA8-D9D9-2545
TEST(AlarmWakeSilent, AnUnknownVolumeFromOff)
{
    WakeRig rig;
    rig.switchedOff();
    rig.sound.level.reset();
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::VolumeUnknown);
    EXPECT_EQ(times(rig, "wake"), 0);
    expectGivenBack(rig);
}

/// Pass 5: unknown volume with the radio on already.
// uses-cert: stamp GOLD 17B2-E679-2FBC-A251
TEST(AlarmWakeSilent, AnUnknownVolumeWithTheRadioOn)
{
    WakeRig rig;
    rig.sound.level.reset();
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::VolumeUnknown);
    EXPECT_EQ(times(rig, "wake"), 0);
    expectStillOn(rig);
}

/// Pass 5: a volume that is never taken ends at the budget, with no wake.
// uses-cert: stamp GOLD 7569-1C1E-8413-52DD
TEST(AlarmWakeSilent, AVolumeNeverTaken)
{
    WakeRig rig;
    rig.switchedOff();
    rig.output.volumeFailure = svc::VolumeError::Failed;
    rig.begin();
    rig.rounds(kEnoughRounds);
    rig.after(svc::kAlarmWakeBudget);
    expectSilent(rig, Outcome::AudioFailed);
    EXPECT_EQ(times(rig, "wake"), 0);
    expectGivenBack(rig);
}

/// Pass 6 refused: what the alarm powered goes off and the volume is not
/// raised.
// uses-cert: stamp GOLD 33AA-2405-E816-259A
TEST(AlarmWakeSilent, ARefusedWakeFromOff)
{
    WakeRig rig;
    rig.switchedOff();
    rig.output.refusal = svc::WakeRefusal::BatteryCritical;
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::WakeRefused);
    EXPECT_EQ(rig.log, (Calls{"supply.may", "supply.on", "ramp.cancel",
                              "volume -45", "wake", "supply.release"}));
}

/// Pass 6 refused with the radio on already.
// uses-cert: stamp GOLD 8C27-E8A8-DBF6-74AD
TEST(AlarmWakeSilent, ARefusedWakeWithTheRadioOn)
{
    WakeRig rig;
    rig.output.refusal = svc::WakeRefusal::Stopping;
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::WakeRefused);
    expectStillOn(rig);
}

/// An update or a restart is refused at once, without waiting.
// uses-cert: stamp GOLD ED55-1EDA-8918-3401
TEST(AlarmWakeSilent, AnUpdateOrARestartIsNotWaitedFor)
{
    for (const auto hold : {svc::WakeHold::Ota, svc::WakeHold::Restart}) {
        WakeRig rig;
        rig.sound.running = false;
        rig.sound.held.insert(hold);
        rig.begin();
        rig.round();
        expectSilent(rig, Outcome::SkippedBusy);
        EXPECT_TRUE(rig.log.empty());
    }
}

/// An update that comes after the power-on gives the radio back.
// uses-cert: stamp GOLD DDD7-B471-6C49-4BCD
TEST(AlarmWakeSilent, AnUpdateAfterThePowerOnFromOff)
{
    WakeRig rig;
    rig.switchedOff();
    rig.sound.running = false;
    rig.begin();
    rig.rounds(kEnoughRounds);
    rig.sound.held.insert(svc::WakeHold::Ota);
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::SkippedBusy);
    expectGivenBack(rig);
}

/// A radio that is stopping makes no sound.
// uses-cert: stamp GOLD F77D-18EE-C1CA-3A27
TEST(AlarmWakeSilent, AStoppingRadioStaysSilent)
{
    WakeRig rig;
    rig.sound.held.insert(svc::WakeHold::Stopping);
    rig.begin();
    rig.rounds(kEnoughRounds);
    expectSilent(rig, Outcome::WakeRefused);
    EXPECT_TRUE(rig.log.empty());
}

/// Nothing is written again however many rounds follow.
// uses-cert: stamp GOLD B246-76E5-23AA-8BDC
TEST(AlarmWakeSilent, OneRecordForOneEvent)
{
    WakeRig rig;
    rig.sound.level.reset();
    rig.begin();
    rig.after(svc::kAlarmWakeBudget);
    rig.after(svc::kAlarmWakeBudget);
    EXPECT_EQ(rig.journal.written.size(), 1U);
    EXPECT_EQ(rig.journal.written.front().id.value(),
              alarm_test::kWakeAlarmId);
    EXPECT_EQ(rig.journal.written.front().minute.fromOrigin().value(),
              alarm_test::kWakeMinute);
    rig.round();
    EXPECT_EQ(rig.seen, svc::WakeProgress::Idle);
}
