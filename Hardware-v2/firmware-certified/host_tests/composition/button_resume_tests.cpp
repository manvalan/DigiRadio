// uses-cert: stamp-file GOLD C7A9-D82F-7A3E-EC49
/// @file
/// Host tests of the radio switched off and on again with the button: the
/// real starter, stopper, sleep timer, source selector and resume, wired
/// as main/ wires them.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "../button_core/toggle_fakes.hpp"
#include "button_resume_test_constants.hpp"
#include "compose/analog_cycle_view.hpp"
#include "compose/chosen_volume_view.hpp"
#include "compose/selector_resume.hpp"
#include "composition/idle_off_keeper.hpp"
#include "composition/sleep_off.hpp"
#include "composition/standby_wake.hpp"
#include "listen_rig.hpp"
#include "sleep_test_constants.hpp"
#include "source_selector_fakes.hpp"
#include "svc/playback_constants.hpp"
#include "svc/sleep_runner.hpp"
#include "svc/source_selector.hpp"

namespace {

using button::ToggleOutcome;
using button_resume_test::kRampRounds;
using button_resume_test::kStationKhz;
using listen_test::kAsked;
using listen_test::kSettled;
using Now = core::Instant<core::ms>;

/// When the mute of the touch off has settled and the supplies are cut.
constexpr Now kCut = kSettled + power::kQuietSettle;
/// When the supplies of the second touch on have settled.
constexpr Now kBack = kCut + platform::kAnalogSettle;

/// The supply read from the real control and gate: a new epoch at every
/// power-on.
// uses-cert: stamp GOLD 80E1-58FF-E997-445C
class LiveSupply final : public svc::IAnalogStatus {
public:
    /// The domain must outlive this.
    // uses-cert: stamp GOLD BFF6-9E28-986F-C8E3
    explicit LiveSupply(const listen_test::Domain& domain) noexcept
        : domain_{domain}
    {
    }

    /// Whether the domain is powered.
    // uses-cert: stamp GOLD 7710-835E-D648-E00E
    [[nodiscard]] bool analogOn() const override
    {
        return domain_.control.state(kSettled).state !=
               power::AnalogState::Off;
    }

    /// The count of the gate.
    // uses-cert: stamp GOLD 7B89-0409-B917-B14D
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return domain_.power.gate.powerEpoch();
    }

private:
    const listen_test::Domain& domain_;
};

/// The real selector over fake ports, and the standby record on it.
// uses-cert: stamp GOLD E1AA-BA93-6542-A09D
struct SoundParts : listen_test::RadioParts {
    // uses-cert: stamp GOLD 478C-08D5-9BBF-74CF
    SoundParts() : RadioParts{power::ChargeSafety::fromBoot(
                       power::StartupReport{})}
    {
    }

    /// Route, mute and volume of the DSP, logged.
    svc_test::FakeBoard board;
    /// The supply as everyone reads it.
    LiveSupply supply{domain};
    /// The volume the listener chose.
    compose::ChosenVolumeView chosen{memory.playback};
    /// The real selection.
    svc::SourceSelector selector{{board.route_, board.mute_, supply,
                                  board.around_, board.volume_, chosen,
                                  board.profile_},
                                 svc::AudioSource::Fm};
    /// The supply as the record and the restore ask it.
    compose::AnalogCycleView cycle{supply};
    /// The standby every actor uses.
    compose::StandbyLedger ledger{selector, cycle};
};

/// The stop, the start and the sleep timer over the sound.
// uses-cert: stamp GOLD 8CF1-63F0-9947-8B7C
struct SwitchParts : SoundParts {
    /// The hold of the stop.
    hold_test::FakeSoundHold held;
    /// The hold of the standby.
    hold_test::FakeSoundHold asleep;
    /// The mailbox of the sleep timer.
    svc::SleepDesk desk{supply};
    /// The ordered switch-off.
    composition::QuietSequence quiet{
        {ledger, dispatcher, control, held, asleep}};
    /// The switch-on by listening.
    composition::ListenStarter starter{composition::ListenPorts{
        dispatcher, control, memory.last, preference, quiet,
        restart}};
    /// The stop of a person.
    composition::ListenStopper stopper{
        {starter, quiet, dispatcher, control, desk}};
};

/// The button over them.
// uses-cert: stamp GOLD C0A2-DADE-5341-6458
struct ToggleParts : SwitchParts {
    /// Whether an update is being received.
    button_test::FakeUpdate update{};
    /// The speaker, none linked.
    listen_test::SetSpeaker speaker{};
    /// The charger reading.
    power::PowerStatusCell power_reading{};
    /// The real view of the listening.
    composition::IdleOffKeeper keeper{
        {control, speaker, ledger, power_reading, domain.battery, update},
        quiet};
    /// The standby of the app, for a touch.
    composition::StandbyWake wake{ledger};
    /// The toggle under test.
    button::PowerToggle toggle{
        {starter, stopper, control, update, keeper, wake}};
};

/// The restore of the services loop.
// uses-cert: stamp GOLD F9D4-C5B5-DB03-B99F
struct RestoreParts : ToggleParts {
    /// The tuner of the restore; its log has the stations.
    svc_test::FakeResumeBoard tuner;
    /// The selection as the restore asks for it.
    compose::SelectorResume source{selector, memory.playback};
    /// The climb of the volume.
    svc::ResumeRamp ramp{board.volume_};
    /// The real restore.
    svc::PlaybackResume resume{
        {memory.playback, board.volume_, source, tuner, cycle, ramp}};
};

/// The radio as the person at the button finds it.
// uses-cert: stamp GOLD 7C70-E6A5-7597-B4B5
struct ButtonRig : RestoreParts {
    /// Saves a source, a station and a volume other than the defaults.
    // uses-cert: stamp GOLD 13F9-D717-BB37-E642
    void remember()
    {
        auto& saved = memory.playback;
        ASSERT_TRUE(saved.chooseSource(svc::AudioSource::Dab, kAsked));
        ASSERT_TRUE(saved.chooseStation(svc::TuneTarget{kStationKhz}, kAsked));
        ASSERT_TRUE(saved.chooseVolume(svc::kResumeVolumeMax, kAsked));
    }

    /// The services loop at that time, until the volume has climbed.
    // uses-cert: stamp GOLD B3FF-5F24-01F4-EE40
    void loop(Now now)
    {
        starter.tick(now);
        quiet.tick(now);
        ASSERT_TRUE(resume.step(now));
        for (int round = 0; round < kRampRounds; ++round) {
            ramp.tick(now);
        }
    }

    /// Saves a state, then touches the radio on and lets it settle.
    // uses-cert: stamp GOLD 7BB5-E271-7371-EC61
    void playing()
    {
        remember();
        ASSERT_EQ(toggle.onTap(kAsked), ToggleOutcome::TurnedOn);
        loop(kSettled);
    }

    /// The touch off, then the loop until the supplies are cut.
    // uses-cert: stamp GOLD 50C8-9756-B991-4A02
    void touchOff()
    {
        ASSERT_EQ(toggle.onTap(kSettled), ToggleOutcome::TurnedOff);
        loop(kCut);
    }

    /// Forgets what the DSP and the tuner were asked so far.
    // uses-cert: stamp GOLD 224B-62B7-CFC1-22E3
    void forgetCalls()
    {
        board.log_.clear();
        board.route_.routed.clear();
        board.volume_.levelsDb.clear();
        tuner.script().log.clear();
    }

    /// Whether the output was opened after its last mute.
    // uses-cert: stamp GOLD BEFC-A8E9-A94F-73C8
    [[nodiscard]] bool audible() const
    {
        const auto found = std::find_if(
            board.log_.rbegin(), board.log_.rend(), [](svc_test::Call call) {
                return call == svc_test::Call::Mute ||
                       call == svc_test::Call::Unmute;
            });
        return found != board.log_.rend() && *found == svc_test::Call::Unmute;
    }

    /// Whether the saved source, station and volume are back.
    // uses-cert: stamp GOLD BF85-38F5-D424-9083
    void expectSavedStateBack() const
    {
        const std::string tuned =
            "tune " + std::to_string(kStationKhz.value());
        EXPECT_EQ(resume.stage(), svc::ResumeStage::Done);
        EXPECT_EQ(selector.current(), svc::AudioSource::Dab);
        ASSERT_FALSE(board.route_.routed.empty());
        EXPECT_EQ(board.route_.routed.back(), svc::AudioSource::Dab);
        EXPECT_EQ(tuner.script().log, std::vector<std::string>{tuned});
        ASSERT_FALSE(board.volume_.levelsDb.empty());
        EXPECT_EQ(board.volume_.levelsDb.front(), svc::kStartupVolumeMax);
        EXPECT_EQ(board.volume_.levelsDb.back(), svc::kResumeVolumeMax);
    }
};

/// The button rig with the sleep timer running on top.
// uses-cert: stamp GOLD 39F2-348A-AF3E-A73B
struct SleepButtonRig : ButtonRig {
    /// What the sleep fades.
    svc::SleepOutput faded{board.volume_, ledger, supply, memory.playback};
    /// The switch-off at the end of the time.
    composition::SleepOff ending{{starter, quiet}};
    /// The hold while fading.
    hold_test::FakeSoundHold fading;
    /// The real sleep timer.
    svc::SleepRunner sleep{desk, faded, ending, fading};

    /// A radio playing with a sleep of two minutes started.
    // uses-cert: stamp GOLD BA3E-C272-5A81-AB91
    void asleepSoon()
    {
        playing();
        ASSERT_TRUE(desk.request(svc::SleepStart{svc_test::kTwoMinutes}));
        sleep.tick(kSettled);
        ASSERT_NE(desk.status().phase, svc::SleepPhase::Idle);
    }
};

}  // namespace

// uses-cert: stamp GOLD C0C6-8DF8-F584-1251
TEST(ButtonResume, OffThenOnBringsTheSavedStateBackAudible)
{
    ButtonRig rig;
    rig.playing();
    rig.touchOff();
    EXPECT_EQ(rig.control.state(kCut).state, power::AnalogState::Off);
    EXPECT_FALSE(rig.ledger.held());
    rig.forgetCalls();

    ASSERT_EQ(rig.toggle.onTap(kCut), ToggleOutcome::TurnedOn);
    rig.loop(kBack);

    EXPECT_EQ(rig.control.state(kBack).state, power::AnalogState::On);
    EXPECT_FALSE(rig.ledger.held());
    EXPECT_EQ(rig.preference.value, power::AutoPreference::On);
    rig.expectSavedStateBack();
    EXPECT_TRUE(rig.audible());
}

// uses-cert: stamp GOLD F4B2-09A5-684F-4699
TEST(ButtonResume, ATouchOffStopsTheSleepTimer)
{
    SleepButtonRig rig;
    rig.asleepSoon();

    rig.touchOff();
    rig.sleep.tick(kCut);

    EXPECT_EQ(rig.desk.status().phase, svc::SleepPhase::Idle);
    ASSERT_EQ(rig.toggle.onTap(kCut), ToggleOutcome::TurnedOn);
    rig.loop(kBack);
    rig.sleep.tick(kBack + svc_test::kTwoMinutesMs);
    rig.quiet.tick(kBack + svc_test::kTwoMinutesMs + power::kQuietSettle);
    EXPECT_EQ(rig.control.state(kBack).state, power::AnalogState::On);
    EXPECT_EQ(rig.preference.value, power::AutoPreference::On);
}
