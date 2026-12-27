// uses-cert: stamp-file GOLD 47B4-FA51-C9F1-8165
/// @file
/// Host tests of the sleep coordinator over the real switch-off of the
/// radio, a fake light sleep and facts the test writes (tasto-lungo-sonno.md,
/// P6 and conditions 2, 4, 6 and 7).

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "button_rig.hpp"
#include "composition/sleep_coordinator.hpp"
#include "power/sleep_constants.hpp"
#include "sleep_fakes.hpp"
#include "sleep_coordinator_test_constants.hpp"

namespace {

using button_rig_test::Now;
using composition::SleepFailure;
using composition::SleepPhase;
using listen_test::kSettled;
using platform::WakeCause;
using power::SleepRefusal;
using sleep_test::kLoopStep;
using Calls = std::vector<std::string>;

/// A playing radio, its sleep and the fakes under it.
// uses-cert: stamp GOLD D5DF-C503-958E-3536
struct SleepRig : button_rig_test::ButtonRig {
    /// The facts of the decision.
    sleep_test::FakeSleepFacts facts;
    /// The light sleep.
    sleep_test::FakeSleepPort port;
    /// The reason of the return.
    sleep_test::FakeSleepRecord record;
    /// What the health reads.
    power::SleepViewCell shown;
    /// The coordinator under test.
    composition::SleepCoordinator sleep{
        {facts, quiet, control, port, record, shown}};

    /// The services loop from one instant to the other, both included.
    // uses-cert: stamp GOLD 71C8-C2EE-1654-A603
    void run(Now from, Now to)
    {
        for (Now at = from; at <= to; at = at + kLoopStep) {
            quiet.tick(at);
            sleep.tick(at);
        }
    }

    /// Plays, asks the sleep and runs the loop until the cut is long done.
    // uses-cert: stamp GOLD E5EF-FC51-B8CA-328E
    void sleepFromPlaying()
    {
        playing();
        ASSERT_TRUE(sleep.ask(kSettled));
        run(kSettled, kAfterCut);
    }

    /// Past the announce and the longest switch-off.
    static constexpr Now kAfterCut =
        kSettled + power::kSleepAnnounce + power::kSleepCutWait;
};

/// After a recheck wait from the end of the switch-off.
constexpr Now kAfterRecheck = SleepRig::kAfterCut + power::kSleepRecheckWait;

}  // namespace

// uses-cert: stamp GOLD 9490-20E4-FEFE-7DEF
TEST(SleepCoordinator, TheAnnounceSwitchesNothingOff)
{
    SleepRig rig;
    rig.playing();

    ASSERT_TRUE(rig.sleep.ask(kSettled));
    rig.run(kSettled, kSettled + power::kSleepAnnounce - sleep_test::kOneMs);

    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Announced);
    EXPECT_TRUE(rig.port.log.empty());
    EXPECT_TRUE(rig.audible());
}

// uses-cert: stamp GOLD 1EE3-1AC8-696C-6891
TEST(SleepCoordinator, ItSleepsOnlyOnceTheSuppliesAreCut)
{
    SleepRig rig;
    rig.sleepFromPlaying();

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "sleep", "restart"}));
    EXPECT_EQ(rig.control.state(SleepRig::kAfterCut).state,
              power::AnalogState::Off);
    EXPECT_EQ(rig.quiet.lastOff(), power::OffCause::Sleep);
}

// uses-cert: stamp GOLD E7B3-8F12-2440-F1F6
TEST(SleepCoordinator, ACutThatFailsNeverSleeps)
{
    SleepRig rig;
    rig.control.broken = true;
    rig.sleepFromPlaying();

    EXPECT_TRUE(rig.port.log.empty());
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Awake);
    EXPECT_EQ(rig.sleep.lastFailure(), SleepFailure::CutFailed);
}

// uses-cert: stamp GOLD C861-21E9-C0E5-41FE
TEST(SleepCoordinator, ARefusalSwitchesNothingOff)
{
    SleepRig rig;
    rig.playing();
    rig.facts.facts.image = boot::ImageTrust::OnTrial;

    const auto asked = rig.sleep.ask(kSettled);
    rig.run(kSettled, SleepRig::kAfterCut);

    ASSERT_FALSE(asked);
    EXPECT_EQ(asked.error(), SleepRefusal::TrialImage);
    EXPECT_EQ(rig.sleep.lastRefusal(), SleepRefusal::TrialImage);
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Awake);
    EXPECT_TRUE(rig.port.log.empty());
    EXPECT_TRUE(rig.audible());
}

// uses-cert: stamp GOLD E403-B2E4-F91D-F53B
TEST(SleepCoordinator, AnUpdateDuringTheAnnounceStopsTheSleep)
{
    SleepRig rig;
    rig.playing();
    ASSERT_TRUE(rig.sleep.ask(kSettled));
    rig.facts.facts.ota = storage::OtaActivity::Running;

    rig.run(kSettled, SleepRig::kAfterCut);

    EXPECT_TRUE(rig.port.log.empty());
    EXPECT_EQ(rig.sleep.lastRefusal(), SleepRefusal::OtaInProgress);
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Awake);
}

// uses-cert: stamp GOLD 73F1-062E-5166-CCFB
TEST(SleepCoordinator, AskingAgainWhileItRunsIsRefused)
{
    SleepRig rig;
    rig.playing();
    ASSERT_TRUE(rig.sleep.ask(kSettled));

    const auto again = rig.sleep.ask(kSettled + kLoopStep);

    ASSERT_FALSE(again);
    EXPECT_EQ(again.error(), SleepRefusal::StillStopping);
}

// uses-cert: stamp GOLD 578E-F5B5-B4C0-9745
TEST(SleepCoordinator, AFailedPrepareComesBackAndStaysReachable)
{
    SleepRig rig;
    rig.port.prepareFails = std::unexpected{platform::PlatformError::Driver};
    rig.sleepFromPlaying();

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "resume"}));
    EXPECT_EQ(rig.sleep.lastFailure(), SleepFailure::PrepareFailed);
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Awake);
}

// uses-cert: stamp GOLD 8E82-6D89-3B5A-60C2
TEST(SleepCoordinator, AResumeThatFailsRestarts)
{
    SleepRig rig;
    rig.port.prepareFails = std::unexpected{platform::PlatformError::Driver};
    rig.port.resumeFails = std::unexpected{platform::PlatformError::Driver};
    rig.sleepFromPlaying();

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "resume", "restart"}));
}

// uses-cert: stamp GOLD 9E60-EFC9-D4B4-F91F
TEST(SleepCoordinator, TheWakeTouchIsConsumed)
{
    SleepRig rig;
    rig.sleepFromPlaying();
    const int ons = rig.control.ons;

    rig.run(SleepRig::kAfterCut, kAfterRecheck);

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "sleep", "restart"}));
    EXPECT_EQ(rig.control.ons, ons);
    EXPECT_FALSE(rig.audible());
}

// uses-cert: stamp GOLD 8E5A-F7DC-4253-98F5
TEST(SleepCoordinator, WithASupplyTheTimerWakesForTheAlarmAndRestarts)
{
    SleepRig rig;
    rig.facts.facts.alarmIn = power::kSleepBatteryRecheck;
    rig.port.wakes = {WakeCause::Timer};
    rig.sleepFromPlaying();

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "sleep", "restart"}));
    ASSERT_EQ(rig.port.timers.size(), 1U);
    EXPECT_EQ(rig.port.timers.front(),
              power::kSleepBatteryRecheck - power::kAlarmWakeLead);
}

// uses-cert: stamp GOLD BFB4-436A-C5C2-7584
TEST(SleepCoordinator, APowerAlertWakeSleepsAgainWithoutARestart)
{
    SleepRig rig;
    rig.port.wakes = {WakeCause::PowerAlert};
    rig.sleepFromPlaying();
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Rechecking);

    rig.run(SleepRig::kAfterCut, kAfterRecheck + kLoopStep);

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "sleep", "prepare", "sleep",
                                   "restart"}));
}

/// The loop runs during the recheck: Wi-Fi or BLE may come back, so every
/// sleep stops them again; a person who switched the radio on meanwhile
/// keeps it awake.
// uses-cert: stamp GOLD 4BD3-63F6-DAE5-DE03
TEST(SleepCoordinator, ATouchDuringTheRecheckKeepsItAwake)
{
    SleepRig rig;
    rig.port.wakes = {WakeCause::PowerAlert};
    rig.sleepFromPlaying();
    ASSERT_EQ(rig.toggle.onTap(SleepRig::kAfterCut),
              button::ToggleOutcome::TurnedOn);

    rig.starter.tick(SleepRig::kAfterCut + kLoopStep);
    rig.run(SleepRig::kAfterCut, kAfterRecheck + kLoopStep);

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "sleep", "resume"}));
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Awake);
}

// uses-cert: stamp GOLD B1CB-50A4-EFB8-16B4
TEST(SleepCoordinator, OnTheBatteryTheTimerRechecksTheCell)
{
    SleepRig rig;
    rig.facts.facts.supply = power::ExternalPower::Absent;
    rig.port.wakes = {WakeCause::Timer};
    rig.sleepFromPlaying();

    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Rechecking);
    ASSERT_EQ(rig.port.timers.size(), 1U);
    EXPECT_EQ(rig.port.timers.front(), power::kSleepBatteryRecheck);
}

// uses-cert: stamp GOLD F942-F707-E99C-3120
TEST(SleepCoordinator, ACriticalBatteryAfterAWakeIsLeftToTheCutOff)
{
    SleepRig rig;
    rig.facts.facts.supply = power::ExternalPower::Absent;
    rig.port.wakes = {WakeCause::PowerAlert};
    rig.sleepFromPlaying();
    rig.facts.facts.battery = power::BatteryState::Critical;

    rig.run(SleepRig::kAfterCut, kAfterRecheck + kLoopStep);

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "sleep", "resume"}));
    EXPECT_EQ(rig.sleep.lastRefusal(), SleepRefusal::BatteryCritical);
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Awake);
}

// uses-cert: stamp GOLD 880D-ADC1-BCA0-9780
TEST(SleepCoordinator, APauseNeverGrantedOnALowBatteryRestartsOnce)
{
    SleepRig rig;
    rig.facts.facts.supply = power::ExternalPower::Absent;
    rig.facts.facts.battery = power::BatteryState::Low;
    rig.port.wakes = {WakeCause::Timer};
    rig.sleepFromPlaying();
    rig.port.prepareFails = std::unexpected{platform::PlatformError::Timeout};
    rig.port.resumeFails = std::unexpected{platform::PlatformError::Driver};

    rig.run(SleepRig::kAfterCut,
            kAfterRecheck +
                core::convertTo<core::ms>(power::kSleepBatteryRecheck));

    EXPECT_EQ(rig.port.log,
              (Calls{"prepare", "sleep", "prepare", "resume", "restart"}));
    EXPECT_EQ(rig.sleep.phase(), SleepPhase::Awake);
}

/// The reason of the return is written once, on the way back (condition 2
/// of the Architetto).
// uses-cert: stamp GOLD 5C74-2807-AFDD-7F62
TEST(SleepCoordinator, AFailedPrepareKeepsItsReasonOnce)
{
    SleepRig rig;
    rig.port.prepareFails = std::unexpected{platform::PlatformError::Driver};
    rig.sleepFromPlaying();

    EXPECT_EQ(rig.record.notes,
              std::vector{power::SleepReturn::PrepareFailed});
}

// uses-cert: stamp GOLD 45A1-E8AE-E3EE-2277
TEST(SleepCoordinator, AButtonWakeKeepsSleptOnce)
{
    SleepRig rig;
    rig.sleepFromPlaying();

    EXPECT_EQ(rig.port.log, (Calls{"prepare", "sleep", "restart"}));
    EXPECT_EQ(rig.record.notes, std::vector{power::SleepReturn::Slept});
}

// uses-cert: stamp GOLD 4AFC-1B29-1C8A-73EC
TEST(SleepCoordinator, ACriticalBatteryAfterAWakeKeepsItsReasonOnce)
{
    SleepRig rig;
    rig.facts.facts.supply = power::ExternalPower::Absent;
    rig.port.wakes = {WakeCause::PowerAlert};
    rig.sleepFromPlaying();
    rig.facts.facts.battery = power::BatteryState::Critical;

    rig.run(SleepRig::kAfterCut, kAfterRecheck + kLoopStep);

    EXPECT_EQ(rig.record.notes,
              std::vector{power::SleepReturn::BatteryCritical});
}

// uses-cert: stamp GOLD 5203-D219-D505-22D9
TEST(SleepCoordinator, ACutThatFailsKeepsNoReason)
{
    SleepRig rig;
    rig.control.broken = true;
    rig.sleepFromPlaying();

    EXPECT_TRUE(rig.record.notes.empty());
}

/// The health sees the announce, then the switch-off, then nothing.
// uses-cert: stamp GOLD FA59-5D36-C854-AEA8
TEST(SleepCoordinator, TheHealthSeesTheAnnounceThenTheSwitchOff)
{
    SleepRig rig;
    rig.playing();
    ASSERT_TRUE(rig.sleep.ask(kSettled));
    rig.run(kSettled, kSettled);
    EXPECT_EQ(rig.shown.sleepView().shown, power::SleepShown::Announced);

    rig.run(kSettled + power::kSleepAnnounce,
            kSettled + power::kSleepAnnounce);
    EXPECT_EQ(rig.shown.sleepView().shown, power::SleepShown::Stopping);

    rig.run(kSettled + power::kSleepAnnounce + kLoopStep, SleepRig::kAfterCut);
    EXPECT_FALSE(rig.shown.sleepView().shown);
}

// uses-cert: stamp GOLD 135F-A2AE-FB80-E438
TEST(SleepCoordinator, TheHealthSeesARefusal)
{
    SleepRig rig;
    rig.facts.facts.image = boot::ImageTrust::OnTrial;
    rig.playing();
    ASSERT_FALSE(rig.sleep.ask(kSettled));

    rig.run(kSettled, kSettled);

    EXPECT_EQ(rig.shown.sleepView().refused, SleepRefusal::TrialImage);
    EXPECT_FALSE(rig.shown.sleepView().shown);
}
