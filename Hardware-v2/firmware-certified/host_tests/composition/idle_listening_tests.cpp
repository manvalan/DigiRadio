// uses-cert: stamp-file GOLD B78B-EE27-2919-7664
/// @file
/// Host tests of the ordered switch-off, of the stop of a person, of the
/// idle switch-off and of the boot preset after them.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "composition/idle_off_keeper.hpp"
#include "core/unit_ranges.hpp"
#include "idle_test_constants.hpp"
#include "listen_rig.hpp"
#include "power/analog_auto_policy.hpp"
#include "power/listening_constants.hpp"
#include "power/power_status_cell.hpp"
#include "svc/station_constants.hpp"

namespace {

using listen_test::kSettled;
using listen_test::ListenRig;
using power::AnalogState;
using power::OffCause;

using Ms = core::Delay<core::ms>;
using Calls = std::vector<std::string>;
using namespace idle_test;

/// The station of these tests.
const svc::TuneTarget kStation{svc::kFmMin};

/// The listening rig with the idle keeper on top.
// uses-cert: stamp GOLD 9756-A93C-6FFB-0077
struct IdleRig : ListenRig {
    /// The speaker.
    listen_test::SetSpeaker speaker{};
    /// The charger readings.
    power::PowerStatusCell supply{};
    /// The update state.
    composition_test::FakeOtaState update{};
    /// The idle switch-off.
    composition::IdleOffKeeper keeper{
        {control, speaker, ledger, supply, domain.battery, update,
         power::IdleOffRule::Enabled},
        quiet};
};

/// Says where the charger is fed from.
// uses-cert: stamp GOLD 057A-FC21-5F43-DAC9
void feed(IdleRig& rig, power::InputSource source)
{
    power::PowerStatus status{};
    status.reading = power::ChargerReading{.status = {}};
    status.reading->status.source = source;
    rig.supply.onRound(status, power::ChargeDecision{});
}

/// A radio playing, its preference stored, on battery.
// uses-cert: stamp GOLD FCAA-3928-7503-8BD2
void playing(IdleRig& rig)
{
    rig.control.log = &rig.log;
    feed(rig, power::InputSource::None);
    ASSERT_TRUE(rig.play(kStation));
    rig.starter.tick(kSettled);
    ASSERT_TRUE(rig.listening());
}

/// The state of the domain at this time.
// uses-cert: stamp GOLD A62A-AAD6-79BF-D3EA
AnalogState domainAt(IdleRig& rig, core::Instant<core::ms> now)
{
    return rig.control.state(now).state;
}

/// One round of the keeper and of the sequence.
// uses-cert: stamp GOLD 4351-B12C-E18B-6A0B
void round(IdleRig& rig, Ms time)
{
    const core::Instant<core::ms> now{time};
    rig.quiet.tick(now);
    rig.keeper.tick(now);
}

/// Rounds kRound apart, both ends included.
// uses-cert: stamp GOLD ECC6-96EE-7D69-60B9
void run(IdleRig& rig, Ms from, Ms to)
{
    for (Ms time = from; time <= to; time = time + kRound) {
        round(rig, time);
    }
}

/// Times the calls hold this one.
// uses-cert: stamp GOLD 9527-3972-55D7-ED14
int count(const Calls& calls, const std::string& call)
{
    return static_cast<int>(std::ranges::count(calls, call));
}

/// The boot preset over the rig, complete long ago.
// uses-cert: stamp GOLD 9947-5F13-B212-9982
struct Preset {
    // uses-cert: stamp GOLD F8BF-5E4C-45CB-6662
    explicit Preset(ListenRig& rig, power::ResumeRule resume)
        : rig_{rig},
          policy{{rig.preference,
                  power::ChargeSafety::fromBoot(power::StartupReport{}),
                  rig.domain.power.gate, boot::GuardAction::ContinueBoot,
                  rig.domain.latch, resume}}
    {
        EXPECT_TRUE(policy.markBootComplete(core::Instant<core::ms>{Ms{0}}));
    }

    /// Applies the preset as the power side does; whether it was allowed.
    // uses-cert: stamp GOLD C295-888F-96AC-C07F
    bool apply(core::Instant<core::ms> now)
    {
        const auto token = rig_.dispatcher.presetToken(
            policy, commands::PresetReason::Boot, now);
        if (token) {
            EXPECT_TRUE(rig_.control.turnOn(*token, now));
        }
        return token.has_value();
    }

    ListenRig& rig_;
    power::AnalogAutoPolicy policy;
};

}  // namespace

// uses-cert: stamp GOLD 0C9F-B3D9-2572-F164
TEST(Stop, MutesWaitsThenSwitchesOffAndStaysOff)
{
    IdleRig rig;
    playing(rig);
    const auto answer = rig.stopper.stop(commands::Channel::Http, kStop);

    EXPECT_EQ(answer, api::ListenStopped::Stopping);
    EXPECT_EQ(rig.log, Calls{"mute"});
    rig.quiet.tick(kQuiet - Ms{1});
    EXPECT_EQ(rig.log, Calls{"mute"});
    rig.quiet.tick(kQuiet);
    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::Off);
    EXPECT_FALSE(rig.listening());
    EXPECT_TRUE(rig.domain.latch.spent());
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Person);
}

// uses-cert: stamp GOLD 51C0-F916-9518-A6C5
TEST(Stop, AFailedMuteStillSwitchesOff)
{
    IdleRig rig;
    playing(rig);
    rig.output.broken = true;
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));
    rig.quiet.tick(kQuiet);

    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::Off);
    EXPECT_EQ(count(rig.log, "unmute"), 0);
}

// uses-cert: stamp GOLD CBB8-3460-52E6-A59B
TEST(Stop, IsAllowedOverBle)
{
    IdleRig rig;
    playing(rig);
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Ble, kStop));
    rig.quiet.tick(kQuiet);

    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::Off);
    EXPECT_FALSE(rig.listening());
}

// uses-cert: stamp GOLD BCC2-4A64-C807-BDAB
TEST(Stop, WithTheDomainOffStillStoresTheChoice)
{
    IdleRig rig;
    rig.preference.value = power::AutoPreference::On;
    const auto answer = rig.stopper.stop(commands::Channel::Http, kStop);

    EXPECT_EQ(answer, api::ListenStopped::AlreadyOff);
    EXPECT_FALSE(rig.listening());
    EXPECT_TRUE(rig.domain.latch.spent());
    EXPECT_FALSE(rig.quiet.stopping());
}

// uses-cert: stamp GOLD 0519-0783-14D9-D435
TEST(Stop, APlayWhileMutingWins)
{
    IdleRig rig;
    playing(rig);
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));
    const auto answer = rig.starter.start(
        kStation, commands::Channel::Http, kStop + Ms{1});
    rig.quiet.tick(kQuiet);

    EXPECT_EQ(answer, api::ListenStart::AlreadyOn);
    EXPECT_EQ(rig.log, (Calls{"mute", "unmute"}));
    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::On);
    EXPECT_TRUE(rig.listening());
}

// uses-cert: stamp GOLD 564A-DB4B-19A1-EA90
TEST(Stop, DuringSettlingWinsAndOnIsNeverStored)
{
    IdleRig rig;
    ASSERT_TRUE(rig.play(kStation));
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http,
                                 listen_test::kAsked));
    rig.starter.tick(kSettled);
    EXPECT_EQ(rig.preference.writes, 0);
    rig.quiet.tick(kQuiet);
    rig.starter.tick(kQuiet);

    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::Off);
    EXPECT_FALSE(rig.listening());
}

// uses-cert: stamp GOLD CB80-134A-391D-B4FE
TEST(Stop, AStandbyOfSomeoneElseIsNotReopened)
{
    IdleRig rig;
    playing(rig);
    ASSERT_TRUE(rig.ledger.enter());
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));
    ASSERT_TRUE(rig.starter.start(kStation, commands::Channel::Http, kStop));

    EXPECT_EQ(rig.log, Calls{"mute"});
}

// uses-cert: stamp GOLD 0D27-74C6-8DFA-095A
TEST(Idle, BatteryWithNoSpeakerCutsOnceAfterTheDelay)
{
    IdleRig rig;
    playing(rig);
    run(rig, kRound, power::kIdleOffDelay);
    EXPECT_EQ(count(rig.log, "off"), 0);
    run(rig, power::kIdleOffDelay + kRound,
        power::kIdleOffDelay * 2 + kFewRounds);

    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_TRUE(rig.listening());
    EXPECT_TRUE(rig.domain.latch.spent());
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Idle);
}

// An unknown speaker counts as listening, however long it stays unknown.
// uses-cert: stamp GOLD B9C0-7FBA-B1AE-86AE
TEST(Idle, AnUnknownSpeakerNeverCuts)
{
    IdleRig rig;
    playing(rig);
    rig.speaker.said = svc::SpeakerListening::Unknown;
    run(rig, kRound, power::kIdleOffDelay * 2);

    EXPECT_EQ(rig.log, Calls{});
}

// The shipped keeper cuts nothing: an hour on battery with no speaker.
// uses-cert: stamp GOLD 3C8F-2F61-0B68-3596
TEST(Idle, ShippedKeeperNeverCuts)
{
    IdleRig rig;
    playing(rig);
    composition::IdleOffKeeper shipped{
        {rig.control, rig.speaker, rig.ledger, rig.supply,
         rig.domain.battery, rig.update},
        rig.quiet};
    for (Ms time = kRound; time <= kOneHour; time = time + kRound) {
        rig.quiet.tick(core::Instant<core::ms>{time});
        shipped.tick(core::Instant<core::ms>{time});
    }

    EXPECT_EQ(rig.log, Calls{});
    EXPECT_FALSE(shipped.view(kLater).idleOffIn);
}

// uses-cert: stamp GOLD C327-42E1-C4B5-A4F2
TEST(Idle, UsbNeverSwitchesOff)
{
    IdleRig rig;
    playing(rig);
    feed(rig, power::InputSource::Adapter);
    run(rig, kRound, power::kIdleOffDelay * 2);

    EXPECT_EQ(rig.log, Calls{});
}

// uses-cert: stamp GOLD 4148-AF8E-E5C9-B36F
TEST(Idle, ASleepStandbyOnBatteryCuts)
{
    IdleRig rig;
    playing(rig);
    rig.speaker.said = svc::SpeakerListening::Listening;
    ASSERT_TRUE(rig.ledger.enter());
    run(rig, kRound, power::kIdleOffDelay + kFewRounds);

    EXPECT_EQ(count(rig.log, "off"), 1);
}

// uses-cert: stamp GOLD 6F87-CBD0-E787-7681
TEST(Idle, APlayStartsTheDelayAgain)
{
    IdleRig rig;
    playing(rig);
    const Ms half{power::kIdleOffDelay.value() / 2};
    run(rig, kRound, half);
    ASSERT_TRUE(rig.starter.start(kStation, commands::Channel::Http,
                                  core::Instant<core::ms>{half}));
    run(rig, half + kRound, power::kIdleOffDelay + kFewRounds);

    EXPECT_EQ(count(rig.log, "off"), 0);
}

// uses-cert: stamp GOLD 411E-E19D-E463-BE7E
TEST(Idle, ARequestJudgedBeforeAPlayIsVoid)
{
    IdleRig rig;
    playing(rig);
    const auto seen = rig.quiet.plays();
    rig.quiet.playAsked();
    rig.quiet.begin(
        {OffCause::Idle, commands::Channel::Http, seen}, kStop);

    EXPECT_FALSE(rig.quiet.stopping());
}

// uses-cert: stamp GOLD 0BA3-0BD0-B7AE-D138
TEST(Idle, DoesNothingWhileAStopIsUnderWay)
{
    IdleRig rig;
    playing(rig);
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));
    rig.keeper.tick(kStop);
    rig.quiet.begin(
        {OffCause::Idle, commands::Channel::Http, rig.quiet.plays()}, kStop);
    rig.quiet.tick(kQuiet);

    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Person);
}

// uses-cert: stamp GOLD 71D8-0757-B848-806E
TEST(View, TellsIdleTimeLeftAndStopping)
{
    IdleRig rig;
    playing(rig);
    round(rig, kRound);
    const auto idle = rig.keeper.view(kStop + kFewRounds);
    EXPECT_EQ(idle.state, power::ListeningState::Idle);
    EXPECT_EQ(idle.idleOffIn, power::kIdleOffDelay - kFewRounds);
    EXPECT_EQ(idle.lastOff, OffCause::None);
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));

    EXPECT_EQ(rig.keeper.view(kStop).state, power::ListeningState::Stopping);
}

// uses-cert: stamp GOLD FD04-233B-5BCB-2E25
TEST(View, NamesACutOfTheBattery)
{
    IdleRig rig;
    playing(rig);
    round(rig, kRound);
    rig.domain.battery.note(power::BatteryState::Critical);
    ASSERT_TRUE(rig.dispatcher.cutAnalogForBattery(rig.control));
    round(rig, kRound * 2);

    EXPECT_EQ(rig.quiet.lastOff(), OffCause::BatteryCritical);
}

// uses-cert: stamp GOLD DAEC-9836-F4BD-D171
TEST(View, NamesACutOfAnUpdate)
{
    IdleRig rig;
    playing(rig);
    round(rig, kRound);
    rig.update.running = true;
    ASSERT_TRUE(rig.domain.power.gate.shutDown());
    round(rig, kRound * 2);

    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Ota);
}

// uses-cert: stamp GOLD B89F-F27B-A9A4-5315
TEST(BootPreset, LeavesAPoweredDomainAndKeepsItsLatch)
{
    IdleRig rig;
    playing(rig);
    Preset preset{rig, power::ResumeRule::Resume};

    EXPECT_FALSE(preset.apply(kLater));
    EXPECT_EQ(rig.control.ons, 1);
    EXPECT_FALSE(rig.domain.latch.spent());
}

// uses-cert: stamp GOLD 4407-2ADC-F0B1-0B89
TEST(BootPreset, MayComeBackOnceAfterABatteryCut)
{
    IdleRig rig;
    playing(rig);
    Preset preset{rig, power::ResumeRule::Resume};
    ASSERT_TRUE(rig.dispatcher.cutAnalogForBattery(rig.control));

    EXPECT_TRUE(preset.apply(kLater));
    ASSERT_TRUE(rig.dispatcher.cutAnalogForBattery(rig.control));
    EXPECT_FALSE(preset.apply(kLater));
}

// uses-cert: stamp GOLD FD1F-E408-4BE2-769B
TEST(BootPreset, DoesNotUndoAnIdleCut)
{
    IdleRig rig;
    playing(rig);
    Preset preset{rig, power::ResumeRule::Resume};
    ASSERT_TRUE(rig.dispatcher.cutAnalogForIdle(rig.control));

    EXPECT_TRUE(rig.listening());
    EXPECT_FALSE(preset.apply(kLater));
}

// uses-cert: stamp GOLD D275-B53D-5249-D667
TEST(BootPreset, StayOffNeverResumes)
{
    IdleRig rig;
    rig.preference.value = power::AutoPreference::On;
    Preset preset{rig, power::ResumeRule::StayOff};

    EXPECT_FALSE(preset.apply(kLater));
}
