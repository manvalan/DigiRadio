// uses-cert: stamp-file GOLD E620-AB2A-444B-4098
/// @file
/// Host tests of the ordered switch-off, of the stop of a person, of the
/// idle switch-off and of the boot preset after them.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "charger_feed.hpp"
#include "composition/idle_off_keeper.hpp"
#include "core/unit_ranges.hpp"
#include "idle_test_constants.hpp"
#include "listen_rig.hpp"
#include "power/analog_auto_policy.hpp"
#include "power/listening_constants.hpp"
#include "power/power_status_cell.hpp"
#include "recovery_shell/flash_busy_state.hpp"
#include "recovery_shell/install_lock.hpp"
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
// uses-cert: stamp GOLD B117-51A2-A77A-7B5E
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
// uses-cert: stamp GOLD 5E56-6755-AE7B-2F83
void feed(IdleRig& rig, power::InputSource source)
{
    rig.supply.onRound(
        composition_test::fedFrom(source), power::ChargeDecision{});
}

/// A radio playing, its preference stored, on battery.
// uses-cert: stamp GOLD 0769-5658-194D-7456
void playing(IdleRig& rig)
{
    rig.control.log = &rig.log;
    feed(rig, power::InputSource::None);
    ASSERT_TRUE(rig.play(kStation));
    rig.starter.tick(kSettled);
    ASSERT_TRUE(rig.listening());
}

/// The state of the domain at this time.
// uses-cert: stamp GOLD AB9A-C874-98E8-47AB
AnalogState domainAt(IdleRig& rig, core::Instant<core::ms> now)
{
    return rig.control.state(now).state;
}

/// One round of the keeper and of the sequence.
// uses-cert: stamp GOLD 7C19-4E31-EE9D-E49D
void round(IdleRig& rig, Ms time)
{
    const core::Instant<core::ms> now{time};
    rig.quiet.tick(now);
    rig.keeper.tick(now);
}

/// Rounds kRound apart, both ends included.
// uses-cert: stamp GOLD EF67-5F21-732F-8A45
void run(IdleRig& rig, Ms from, Ms to)
{
    for (Ms time = from; time <= to; time = time + kRound) {
        round(rig, time);
    }
}

/// Times the calls hold this one.
// uses-cert: stamp GOLD EC33-17F4-53C1-E661
int count(const Calls& calls, const std::string& call)
{
    return static_cast<int>(std::ranges::count(calls, call));
}

/// The boot preset over the rig, complete long ago.
// uses-cert: stamp GOLD 24A8-2E51-720D-AA1D
struct Preset {
    // uses-cert: stamp GOLD CF6F-5699-756F-7A4C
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
    // uses-cert: stamp GOLD 3D75-3472-58C6-D4CB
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

/// The listening rig with the keeper reading the real busy flash.
// uses-cert: stamp GOLD 488A-73CB-800F-5337
struct InstallIdleRig : IdleRig {
    recovery_shell::SlotClaim claim;
    recovery_shell::InstallLock lock{domain.power.gate, claim};
    recovery_shell::FlashBusyState busy{update, claim};
    /// The keeper the board wires, with the rule on.
    composition::IdleOffKeeper busyKeeper{
        {control, speaker, ledger, supply, domain.battery, busy,
         power::IdleOffRule::Enabled},
        quiet};

    /// Rounds of the busy keeper and of the sequence, both ends included.
    // uses-cert: stamp GOLD BC76-E4E0-841B-3A76
    void rounds(Ms from, Ms to)
    {
        for (Ms time = from; time <= to; time = time + kRound) {
            quiet.tick(core::Instant<core::ms>{time});
            busyKeeper.tick(core::Instant<core::ms>{time});
        }
    }
};

}  // namespace

// uses-cert: stamp GOLD 4222-755B-1A63-7AF2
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

// uses-cert: stamp GOLD EC67-CE13-F34A-6249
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

// uses-cert: stamp GOLD 9836-E5D9-A7B0-28B6
TEST(Stop, IsAllowedOverBle)
{
    IdleRig rig;
    playing(rig);
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Ble, kStop));
    rig.quiet.tick(kQuiet);

    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::Off);
    EXPECT_FALSE(rig.listening());
}

// uses-cert: stamp GOLD FC07-F4A5-B09F-7442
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

// uses-cert: stamp GOLD 60B3-12B0-E65F-CFFD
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

// Switching off is always allowed: a pending restart refuses no stop.
// uses-cert: stamp GOLD 5497-0EF5-945B-D345
TEST(Stop, APendingRestartStillSwitchesOff)
{
    IdleRig rig;
    playing(rig);
    rig.restart.value = core::RestartPending::Yes;

    const auto answer = rig.stopper.stop(commands::Channel::Http, kStop);
    rig.quiet.tick(kQuiet);

    EXPECT_EQ(answer, api::ListenStopped::Stopping);
    EXPECT_EQ(domainAt(rig, kQuiet), AnalogState::Off);
}

// With the domain off the stop is answered too.
// uses-cert: stamp GOLD A96D-53D2-60C5-3D3D
TEST(Stop, APendingRestartStillAnswersAStopWithTheDomainOff)
{
    IdleRig rig;
    rig.restart.value = core::RestartPending::Yes;

    const auto answer = rig.stopper.stop(commands::Channel::Http, kStop);

    EXPECT_EQ(answer, api::ListenStopped::AlreadyOff);
}

// uses-cert: stamp GOLD 536A-D025-C568-C269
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

// uses-cert: stamp GOLD 81A1-C0C5-8424-676B
TEST(Stop, AStandbyOfSomeoneElseIsNotReopened)
{
    IdleRig rig;
    playing(rig);
    ASSERT_TRUE(rig.ledger.enter());
    ASSERT_TRUE(rig.stopper.stop(commands::Channel::Http, kStop));
    ASSERT_TRUE(rig.starter.start(kStation, commands::Channel::Http, kStop));

    EXPECT_EQ(rig.log, Calls{"mute"});
}

// uses-cert: stamp GOLD 3879-F717-96BF-ABE2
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
// uses-cert: stamp GOLD B760-DBE9-C582-1CB5
TEST(Idle, AnUnknownSpeakerNeverCuts)
{
    IdleRig rig;
    playing(rig);
    rig.speaker.said = svc::SpeakerListening::Unknown;
    run(rig, kRound, power::kIdleOffDelay * 2);

    EXPECT_EQ(rig.log, Calls{});
}

// The shipped keeper cuts nothing: an hour on battery with no speaker.
// uses-cert: stamp GOLD EB87-29FD-2800-B8D0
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

// uses-cert: stamp GOLD 4F2B-2E52-D265-86D8
TEST(Idle, UsbNeverSwitchesOff)
{
    IdleRig rig;
    playing(rig);
    feed(rig, power::InputSource::Adapter);
    run(rig, kRound, power::kIdleOffDelay * 2);

    EXPECT_EQ(rig.log, Calls{});
}

/// VBUS_STAT 000 with PG_STAT good is an adapter not named yet: the board
/// is fed, so the idle switch-off never acts (Verifica 1, PR 327).
// uses-cert: stamp GOLD 974A-7F90-C9B9-F6AE
TEST(Idle, PowerGoodWithNoInputNamedNeverSwitchesOff)
{
    IdleRig rig;
    playing(rig);
    power::PowerStatus status =
        composition_test::fedFrom(power::InputSource::None);
    status.reading->status.input = power::InputPower::Good;
    rig.supply.onRound(status, power::ChargeDecision{});
    run(rig, kRound, power::kIdleOffDelay * 2);

    EXPECT_EQ(rig.log, Calls{});
}

// uses-cert: stamp GOLD 1885-F18B-A7F6-B981
TEST(Idle, ASleepStandbyOnBatteryCuts)
{
    IdleRig rig;
    playing(rig);
    rig.speaker.said = svc::SpeakerListening::Listening;
    ASSERT_TRUE(rig.ledger.enter());
    run(rig, kRound, power::kIdleOffDelay + kFewRounds);

    EXPECT_EQ(count(rig.log, "off"), 1);
}

// uses-cert: stamp GOLD 8D56-901B-EAA1-B15D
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

// uses-cert: stamp GOLD 3DC2-A02B-B18E-4CD2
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

// uses-cert: stamp GOLD 44A2-E38D-D35C-C6E0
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

// uses-cert: stamp GOLD 3E5B-632D-8E4F-3388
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

// uses-cert: stamp GOLD F402-48B4-8D7E-046B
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

// uses-cert: stamp GOLD 281C-63AA-9206-11E4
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

// uses-cert: stamp GOLD A547-7722-C661-E964
TEST(BootPreset, LeavesAPoweredDomainAndKeepsItsLatch)
{
    IdleRig rig;
    playing(rig);
    Preset preset{rig, power::ResumeRule::Resume};

    EXPECT_FALSE(preset.apply(kLater));
    EXPECT_EQ(rig.control.ons, 1);
    EXPECT_FALSE(rig.domain.latch.spent());
}

// uses-cert: stamp GOLD 963E-B5F3-DE95-15E5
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

// uses-cert: stamp GOLD 5679-3908-CCA2-AF32
TEST(BootPreset, DoesNotUndoAnIdleCut)
{
    IdleRig rig;
    playing(rig);
    Preset preset{rig, power::ResumeRule::Resume};
    ASSERT_TRUE(rig.dispatcher.cutAnalogForIdle(rig.control));

    EXPECT_TRUE(rig.listening());
    EXPECT_FALSE(preset.apply(kLater));
}

// uses-cert: stamp GOLD 2F8C-1215-963E-670E
TEST(BootPreset, StayOffNeverResumes)
{
    IdleRig rig;
    rig.preference.value = power::AutoPreference::On;
    Preset preset{rig, power::ResumeRule::StayOff};

    EXPECT_FALSE(preset.apply(kLater));
}

// The keeper does not stop for the busy flash: during the download, when
// the analog may still be on, the idle switch-off runs as at rest. The
// round after the cut reads a busy flash and gives the update as cause.
// uses-cert: stamp GOLD 1A99-D5FD-453F-B73A
TEST(IdleInstall, TheDownloadDoesNotHoldTheSwitchOffBack)
{
    InstallIdleRig rig;
    playing(rig);
    rig.lock.announce();
    rig.rounds(kRound, power::kIdleOffDelay + kFewRounds);

    EXPECT_EQ(rig.log, (Calls{"mute", "off"}));
    EXPECT_EQ(rig.quiet.lastOff(), OffCause::Ota);
    EXPECT_TRUE(rig.busy.inProgress());
}

// While the installer holds the slot the analog cannot come on, so there is
// nothing to switch off; once it is free the rule acts as before.
// uses-cert: stamp GOLD 19DC-17FA-B016-2ACB
TEST(IdleInstall, NothingToSwitchOffUntilTheClaimIsFree)
{
    InstallIdleRig rig;
    rig.control.log = &rig.log;
    feed(rig, power::InputSource::None);
    rig.lock.take();
    EXPECT_FALSE(rig.play(kStation));
    rig.rounds(kRound, power::kIdleOffDelay + kFewRounds);
    EXPECT_EQ(count(rig.log, "off"), 0);

    rig.lock.release();
    playing(rig);
    const Ms from = power::kIdleOffDelay + kFewRounds + kRound;
    rig.rounds(from, from + power::kIdleOffDelay + kFewRounds);
    EXPECT_EQ(count(rig.log, "off"), 1);
}
