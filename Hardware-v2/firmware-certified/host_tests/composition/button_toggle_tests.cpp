// uses-cert: stamp-file GOLD D299-E7BF-DC60-BB31
/// @file
/// Host tests of the touch of the button over the real starter, stopper,
/// analog control and gate.

#include <gtest/gtest.h>

#include <algorithm>

#include <string>
#include <vector>

#include "../button_core/toggle_fakes.hpp"
#include "composition/idle_off_keeper.hpp"
#include "composition/standby_wake.hpp"
#include "listen_rig.hpp"
#include "../power_core/electrical_samples.hpp"
#include "button/button_words.hpp"
#include "composition/battery_cutoff.hpp"
#include "power/listening_constants.hpp"
#include "power/power_thresholds_constants.hpp"
#include "svc/sleep_desk.hpp"

using button::ToggleOutcome;
using listen_test::kAsked;
using listen_test::kSettled;

namespace {

/// Half way through the mute of a stop asked at kSettled.
constexpr auto kMuting =
    kSettled + core::Delay<core::ms>{power::kQuietSettle.value() / 2};

/// Well after the mute of a stop asked at kSettled.
constexpr auto kLater = kSettled + power::kQuietSettle + power::kQuietSettle;

/// The toggle over the starter and the stopper of the listening rig.
// uses-cert: stamp GOLD 46FB-05F2-3A5B-3059
struct TouchRig : listen_test::ListenRig {
    /// Whether an update is being received.
    button_test::FakeUpdate update{};
    /// The speaker, none linked.
    listen_test::SetSpeaker speaker{};
    /// The charger reading.
    power::PowerStatusCell supply{};
    /// The real view of the listening.
    composition::IdleOffKeeper keeper{
        {control, speaker, ledger, supply, domain.battery, update}, quiet};
    /// The standby of the app, for a touch.
    composition::StandbyWake wake{ledger};
    /// The toggle under test.
    button::PowerToggle toggle{
        {starter, stopper, control, update, keeper, wake}};

    /// Switches on, settles and touches the radio off: the mute runs.
    // uses-cert: stamp GOLD 78DE-1E44-8365-4496
    void touchItOff()
    {
        static_cast<void>(toggle.onTap(kAsked));
        starter.tick(kSettled);
        static_cast<void>(toggle.onTap(kSettled));
    }

    /// Mutes, waits and cuts, as the services loop does.
    // uses-cert: stamp GOLD 64BF-3D6A-D180-BB12
    void runTheStop()
    {
        quiet.tick(kSettled);
        quiet.tick(kSettled + power::kQuietSettle);
    }
};

}  // namespace

// uses-cert: stamp GOLD E06F-141F-7CD7-A846
TEST(ButtonTouch, OnThenOffLeavesThePreferenceAsAPersonWould)
{
    TouchRig rig;
    rig.control.log = &rig.log;

    EXPECT_EQ(rig.toggle.onTap(kAsked), ToggleOutcome::TurnedOn);
    rig.starter.tick(kSettled);
    EXPECT_TRUE(rig.listening());

    EXPECT_EQ(rig.toggle.onTap(kSettled), ToggleOutcome::TurnedOff);
    rig.runTheStop();

    EXPECT_EQ(rig.log, (std::vector<std::string>{"mute", "off"}));
    EXPECT_FALSE(rig.listening());
    EXPECT_EQ(rig.preference.source, platform::CommandSource::Button);
}

// uses-cert: stamp GOLD E0AF-329F-BD07-CDF7
TEST(ButtonTouch, BeforeARestartNothingSwitchesOn)
{
    TouchRig rig;
    rig.restart.value = core::RestartPending::Yes;

    EXPECT_EQ(rig.toggle.onTap(kAsked), ToggleOutcome::RefusedRestart);

    EXPECT_EQ(rig.control.ons, 0);
    EXPECT_EQ(rig.preference.writes, 0);
}

// uses-cert: stamp GOLD 99D4-E16E-85F0-A354
TEST(ButtonTouch, ATouchDuringTheMuteCancelsTheStop)
{
    TouchRig rig;
    rig.control.log = &rig.log;
    rig.touchItOff();

    EXPECT_EQ(rig.toggle.onTap(kMuting), ToggleOutcome::TurnedOn);
    rig.runTheStop();

    EXPECT_EQ(rig.log, (std::vector<std::string>{"mute", "unmute"}));
    EXPECT_EQ(rig.control.state(kMuting).state, power::AnalogState::On);
    EXPECT_TRUE(rig.listening());
}

// uses-cert: stamp GOLD 955F-613D-794E-E365
TEST(ButtonTouch, DuringTheMuteBeforeARestartTheStopStillRuns)
{
    TouchRig rig;
    rig.control.log = &rig.log;
    rig.touchItOff();
    rig.restart.value = core::RestartPending::Yes;

    EXPECT_EQ(rig.toggle.onTap(kMuting), ToggleOutcome::RefusedRestart);
    rig.runTheStop();

    EXPECT_EQ(rig.log, (std::vector<std::string>{"mute", "off"}));
}

namespace {

/// The touch rig with the real cut-off of a critical battery, over the same
/// output, hold of the standby, analog control and latch.
// uses-cert: stamp GOLD 25AE-E821-C5A3-4489
struct CutRig : TouchRig {
    /// The mailbox of the sleep timer the cut-off ends.
    svc::SleepDesk desk{status};
    /// The cut-off under test with the touch.
    composition::BatteryCutoff cutoff{
        {output, update, desk, asleep}, {dispatcher, control},
        {domain.battery}};

    /// A battery critical long enough, as the power side feeds it: the
    /// cut-off holds, mutes and sends the off.
    // uses-cert: stamp GOLD D55E-219C-2389-A3CF
    void criticalFrom(core::Instant<core::ms> from)
    {
        const auto empty = power_test::onBattery(0);
        cutoff.apply(empty, from);
        cutoff.apply(empty, from + power::kBatteryHold);
    }
};

}  // namespace

/// A critical battery whose cut failed leaves the domain on and the radio
/// held silent: a touch never lifts the hold nor powers anything, so the
/// output stays shut (ascolto-a-batteria-critica.md, K2).
// uses-cert: stamp GOLD 5032-5BAC-D345-73B2
TEST(ButtonTouch, OnACriticalBatteryAfterAFailedCutATouchKeepsItShut)
{
    CutRig rig;
    rig.control.log = &rig.log;
    ASSERT_EQ(rig.toggle.onTap(kAsked), ToggleOutcome::TurnedOn);
    rig.starter.tick(kSettled);
    rig.control.broken = true;
    rig.criticalFrom(kSettled);
    const auto after = kSettled + power::kBatteryHold;
    ASSERT_EQ(rig.control.state(after).state, power::AnalogState::On);
    const int ons = rig.control.ons;
    rig.log.clear();

    EXPECT_NE(rig.toggle.onTap(after), ToggleOutcome::TurnedOn);
    rig.quiet.tick(after + power::kQuietSettle);

    EXPECT_EQ(std::ranges::count(rig.log, "unmute"), 0);
    EXPECT_EQ(rig.control.ons, ons);
    EXPECT_TRUE(rig.asleep.held);
}

/// Once the cut of a critical battery went through, a touch is refused
/// with the word of the analog domain, battery_critical, the same as
/// POST /api/analog/on (K2).
// uses-cert: stamp GOLD E0BC-E8DA-EFCA-737F
TEST(ButtonTouch, OnACriticalBatteryATouchSaysBatteryCritical)
{
    CutRig rig;
    ASSERT_EQ(rig.toggle.onTap(kAsked), ToggleOutcome::TurnedOn);
    rig.starter.tick(kSettled);
    rig.criticalFrom(kSettled);
    const auto after = kSettled + power::kBatteryHold;
    ASSERT_EQ(rig.control.state(after).state, power::AnalogState::Off);
    const int ons = rig.control.ons;

    const auto outcome = rig.toggle.onTap(after);

    EXPECT_EQ(button::wordOf(outcome), "battery_critical");
    EXPECT_EQ(rig.control.ons, ons);
}

/// The app put the radio in standby: a touch leaves it and the radio
/// plays, it is not switched off.
// uses-cert: stamp GOLD 6A8E-6776-7A12-92BB
TEST(ButtonTouch, ARadioTheAppHoldsInStandbyWakesAtATouch)
{
    TouchRig rig;
    rig.control.log = &rig.log;
    EXPECT_EQ(rig.toggle.onTap(kAsked), ToggleOutcome::TurnedOn);
    rig.starter.tick(kSettled);
    ASSERT_TRUE(rig.ledger.enter());
    ASSERT_TRUE(rig.ledger.held());

    EXPECT_EQ(rig.toggle.onTap(kSettled), ToggleOutcome::Woke);

    rig.starter.tick(kLater);

    EXPECT_FALSE(rig.ledger.held());
    EXPECT_EQ(rig.log, (std::vector<std::string>{"mute", "unmute"}));
    EXPECT_EQ(rig.control.ons, 1);
    EXPECT_TRUE(rig.listening());
}

/// A stop whose cut failed leaves the domain on and the sound held. The
/// start of a touch lifts the holds and reopens, as a start of the app
/// does, before the standby is left: the unmute is never refused.
// uses-cert: stamp GOLD 5A18-3148-325D-72B7
TEST(ButtonTouch, AfterACutThatFailedTheStartLiftsTheHoldsFirst)
{
    TouchRig rig;
    rig.control.log = &rig.log;
    rig.output.gate = &rig.asleep;
    rig.touchItOff();
    rig.control.broken = true;
    rig.runTheStop();
    ASSERT_TRUE(rig.asleep.held);

    EXPECT_EQ(rig.toggle.onTap(kLater), ToggleOutcome::Woke);

    EXPECT_FALSE(rig.asleep.held);
    EXPECT_EQ(rig.log,
              (std::vector<std::string>{"mute", "off", "unmute"}));
}

