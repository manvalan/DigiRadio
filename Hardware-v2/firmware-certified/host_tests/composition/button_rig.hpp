// uses-cert: stamp-file GOLD AE69-8953-3CFD-15B3
/// @file
/// The radio as the person at the button finds it: the real starter,
/// stopper, sleep timer, source selector and resume over fake ports, wired
/// as main/ wires them. Shared by the button test files.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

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

namespace button_rig_test {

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
// uses-cert: stamp GOLD 84D0-0C31-29AF-8F0E
class LiveSupply final : public svc::IAnalogStatus {
public:
    /// The domain must outlive this.
    // uses-cert: stamp GOLD 1766-51BB-52E2-331D
    explicit LiveSupply(const listen_test::Domain& domain) noexcept
        : domain_{domain}
    {
    }

    /// Whether the domain is powered.
    // uses-cert: stamp GOLD 3CB7-00A0-E935-85C3
    [[nodiscard]] bool analogOn() const override
    {
        return domain_.control.state(kSettled).state !=
               power::AnalogState::Off;
    }

    /// The count of the gate.
    // uses-cert: stamp GOLD 91A9-13AB-3580-01E2
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return domain_.power.gate.powerEpoch();
    }

private:
    const listen_test::Domain& domain_;
};

/// The real selector over fake ports, and the standby record on it.
// uses-cert: stamp GOLD 40C4-092C-1576-B10C
struct SoundParts : listen_test::RadioParts {
    // uses-cert: stamp GOLD 0456-D7B4-1F57-5B4E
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
// uses-cert: stamp GOLD 98D6-8ADF-03C1-F1D1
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
        restart, domain.battery}};
    /// The stop of a person.
    composition::ListenStopper stopper{
        {starter, quiet, dispatcher, control, desk}};
};

/// The button over them.
// uses-cert: stamp GOLD B696-96F0-7DC6-EC1B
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
// uses-cert: stamp GOLD 96AC-A393-6295-C1B0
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
// uses-cert: stamp GOLD 824A-2775-B76E-E289
struct ButtonRig : RestoreParts {
    /// Saves a source, a station and a volume other than the defaults.
    // uses-cert: stamp GOLD FC6A-BB53-B2F3-7A4B
    void remember()
    {
        auto& saved = memory.playback;
        ASSERT_TRUE(saved.chooseSource(svc::AudioSource::Dab, kAsked));
        ASSERT_TRUE(saved.chooseStation(svc::TuneTarget{kStationKhz}, kAsked));
        ASSERT_TRUE(saved.chooseVolume(svc::kResumeVolumeMax, kAsked));
    }

    /// The services loop at that time, until the volume has climbed.
    // uses-cert: stamp GOLD 3744-3C9E-7108-86B0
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
    // uses-cert: stamp GOLD 1683-C8E3-4E22-35DF
    void playing()
    {
        remember();
        ASSERT_EQ(toggle.onTap(kAsked), ToggleOutcome::TurnedOn);
        loop(kSettled);
    }

    /// The touch off, then the loop until the supplies are cut.
    // uses-cert: stamp GOLD B701-CDD2-8B79-742F
    void touchOff()
    {
        ASSERT_EQ(toggle.onTap(kSettled), ToggleOutcome::TurnedOff);
        loop(kCut);
    }

    /// Forgets what the DSP and the tuner were asked so far.
    // uses-cert: stamp GOLD 19AA-2EE9-79B5-2DFE
    void forgetCalls()
    {
        board.log_.clear();
        board.route_.routed.clear();
        board.volume_.levelsDb.clear();
        tuner.script().log.clear();
    }

    /// Whether the output was opened after its last mute.
    // uses-cert: stamp GOLD 7927-ECBC-B300-E339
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
    // uses-cert: stamp GOLD 2A01-27C7-588B-F73F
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
// uses-cert: stamp GOLD 85CD-E74A-C8B0-2372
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
    // uses-cert: stamp GOLD 00A7-3F42-6A5B-28D8
    void asleepSoon()
    {
        playing();
        ASSERT_TRUE(desk.request(svc::SleepStart{svc_test::kTwoMinutes}));
        sleep.tick(kSettled);
        ASSERT_NE(desk.status().phase, svc::SleepPhase::Idle);
    }
};

}  // namespace button_rig_test
