// uses-cert: stamp-file GOLD 4141-70F2-9FBC-0224
/// @file
/// Host tests of the mixer over the DSP task.

#include <gtest/gtest.h>

#include <array>
#include <utility>
#include <variant>
#include <vector>

#include "dsp_ports_test_constants.hpp"
#include "mixer_bench.hpp"
#include "scripted_dsp.hpp"

namespace {

using dsp::MixerChange;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MixerRefusal;
using dsp::MuteState;
using dsp_ports::test::MixerBench;
using dsp_ports::test::ScriptedDsp;
namespace mix = dsp::mixer;

/// What a refused request left queued.
// uses-cert: stamp GOLD 5E0C-C026-0F83-B398
MixerRefusal refusedWithNothingQueued(
    MixerBench& bench, const std::vector<MixerChange>& changes)
{
    const auto applied = bench.mixer.apply(changes);
    EXPECT_FALSE(bench.mailbox.takeNext());
    return applied.error();
}

/// Whether the request is told busy and the DSP task takes nothing.
// uses-cert: stamp GOLD AF54-485A-13DB-BEE8
bool busyWithNothingSent(
    MixerBench& bench, const std::vector<MixerChange>& changes)
{
    ScriptedDsp chip{bench.mailbox};
    const auto applied = bench.mixer.apply(changes);
    return chip.commands().empty() && !applied &&
           applied.error() == MixerRefusal::Busy;
}

/// One request of each kind, every one of which moves the running chip.
const std::vector<MixerChange> kOneOfEachKind{
    mix::SetInputMute{MixerInput::Radio, MuteState::Passing},
    mix::SetInputLevel{MixerInput::Radio, dsp_ports::test::kWantedTrim},
    mix::SetOutputLevel{MixerOutput::BtSpeaker,
                        dsp_ports::test::kWantedVolume},
    mix::SetOutputMute{MixerOutput::BtSpeaker, MuteState::Muted}};

/// Publishes a running chip whose listened input is muted.
// uses-cert: stamp GOLD 8E4B-C5B5-44D7-25E2
void runMuted(MixerBench& bench)
{
    bench.run({dsp_ports::test::kChipVolumeDb, true, {}});
}

/// A change of Bluetooth's trim.
const std::vector<MixerChange> kTrimChange{mix::SetInputLevel{
    MixerInput::Bluetooth, dsp_ports::test::kWantedTrim}};

}  // namespace

/// A running chip is shown as it was read.
// uses-cert: stamp GOLD E3BB-3310-C7B2-3327
TEST(MixerAdapter, ShowsWhatTheChipHolds)
{
    MixerBench bench;
    bench.run({dsp_ports::test::kChipVolumeDb, true, {}}, MuteState::Muted);
    bench.source.current = svc::AudioSource::Bluetooth;
    const auto view = bench.mixer.view();
    const auto& state = view.state;
    EXPECT_EQ(state.listening(), MixerInput::Bluetooth);
    EXPECT_EQ(state.input(MixerInput::Bluetooth).level.value(),
              dsp_ports::test::kChipTrim);
    EXPECT_EQ(state.input(MixerInput::Bluetooth).mute, MuteState::Muted);
    EXPECT_EQ(state.input(MixerInput::Radio).mute, MuteState::Passing);
    EXPECT_EQ(state.output(MixerOutput::BtSpeaker).level.value(),
              dsp_ports::test::kChipVolume);
    EXPECT_EQ(state.output(MixerOutput::BtSpeaker).mute, MuteState::Muted);
}

/// Only the listened input can be muted.
// uses-cert: stamp GOLD A411-F26E-DCA5-4D7F
TEST(MixerAdapter, OnlyTheListenedInputHasAMute)
{
    MixerBench bench;
    bench.run();
    const auto view = bench.mixer.view();
    const auto& inputs = view.capabilities.inputs;
    EXPECT_EQ(inputs[0].mute, dsp::MuteKind::Ramped);
    EXPECT_EQ(inputs[1].mute, dsp::MuteKind::Unavailable);
    EXPECT_EQ(refusedWithNothingQueued(bench,
                  {mix::SetInputMute{MixerInput::Esp32, MuteState::Muted}}),
              MixerRefusal::NoMute);
}

/// Without the supply the stored levels are shown, with every mute open.
// uses-cert: stamp GOLD 6105-94A6-C88B-FAD8
TEST(MixerAdapter, ShowsTheStoredLevelsWithoutTheSupply)
{
    MixerBench bench;
    const auto view = bench.mixer.view();
    const auto& state = view.state;
    EXPECT_EQ(state.output(MixerOutput::BtSpeaker).level.value(),
              dsp_ports::test::kChosenVolume);
    EXPECT_EQ(state.input(MixerInput::Bluetooth).level.value(),
              dsp_ports::test::kZeroLevel);
    EXPECT_EQ(state.input(MixerInput::Radio).mute, MuteState::Passing);
    EXPECT_EQ(state.output(MixerOutput::BtSpeaker).mute, MuteState::Passing);
}

/// A volume below the range is shown as its lowest value.
// uses-cert: stamp GOLD F316-60D4-BDC0-7F23
TEST(MixerAdapter, ShowsASilentChipAtTheBottomOfTheRange)
{
    MixerBench bench;
    bench.run({dsp_ports::test::kSilentVolumeDb, false, {}});
    EXPECT_EQ(bench.mixer.view().state.output(MixerOutput::BtSpeaker)
                  .level.value(),
              core::VolumeRange::kMin);
}

/// The beep has no input of its own to mute.
// uses-cert: stamp GOLD CF1E-8E6B-AD01-56AC
TEST(MixerAdapter, HasNoInputMuteWhileTheBeepPlays)
{
    MixerBench bench;
    bench.run({dsp_ports::test::kChipVolumeDb, true, {}});
    bench.source.current = svc::AudioSource::Beep;
    const auto view = bench.mixer.view();
    EXPECT_EQ(view.state.listening(), MixerInput::Radio);
    EXPECT_EQ(view.capabilities.inputs[0].mute, dsp::MuteKind::Unavailable);
}

/// Each change becomes its command of the DSP task: the two mutes first,
/// then the two raisings.
// uses-cert: stamp GOLD EE2F-806F-4C1A-0378
TEST(MixerAdapter, SendsTheCommandsClosingFirst)
{
    MixerBench bench;
    bench.run();
    ScriptedDsp chip{bench.mailbox};
    const std::vector<MixerChange> changes{
        mix::SetInputLevel{MixerInput::Bluetooth,
                           dsp_ports::test::kWantedTrim},
        mix::SetInputMute{MixerInput::Radio, MuteState::Muted},
        mix::SetOutputLevel{MixerOutput::BtSpeaker,
                            dsp_ports::test::kWantedVolume},
        mix::SetOutputMute{MixerOutput::BtSpeaker, MuteState::Muted}};
    EXPECT_TRUE(bench.mixer.apply(changes));
    const auto seen = chip.commands();
    ASSERT_EQ(seen.size(), changes.size());
    EXPECT_TRUE(std::holds_alternative<dsp::Mute>(seen[0]));
    EXPECT_TRUE(std::holds_alternative<dsp::SetOutputMute>(
        std::get<dsp::PathCommand>(seen[1])));
    const auto& trim = std::get<dsp::SetSourceTrim>(
        std::get<dsp::PathCommand>(seen[2]));
    EXPECT_DOUBLE_EQ(trim.gain.decibels(), dsp_ports::test::kWantedTrimDb);
    EXPECT_DOUBLE_EQ(std::get<dsp::SetVolumeDb>(seen.back()).db,
                     dsp_ports::test::kWantedVolumeDb);
}

/// A refused change stops the whole request.
// uses-cert: stamp GOLD AB1F-52EA-68CA-9BF2
TEST(MixerAdapter, SendsNothingWhenOneChangeIsRefused)
{
    MixerBench bench;
    bench.run();
    std::vector<MixerChange> changes = kTrimChange;
    changes.push_back(mix::SetOutputMute{
        MixerOutput::Toslink, MuteState::Muted});
    EXPECT_EQ(refusedWithNothingQueued(bench, changes),
              MixerRefusal::NoMute);
}

/// A trim above the top of its range is refused, not clamped.
// uses-cert: stamp GOLD 850C-CF11-675E-6046
TEST(MixerAdapter, RefusesATrimAboveTheTopOfTheRange)
{
    MixerBench bench;
    bench.run();
    EXPECT_EQ(refusedWithNothingQueued(bench,
                  {mix::SetInputLevel{MixerInput::Radio,
                                      dsp_ports::test::kTrimAboveTop}}),
              MixerRefusal::OutOfRange);
}

/// Without the supply nothing is queued.
// uses-cert: stamp GOLD 7215-A2CF-3995-653A
TEST(MixerAdapter, RefusesWithTheSupplyOff)
{
    MixerBench bench;
    EXPECT_EQ(refusedWithNothingQueued(bench, kTrimChange),
              MixerRefusal::AnalogOff);
}

/// A chip that does not run yet takes nothing.
// uses-cert: stamp GOLD 4767-9EE7-6C21-032B
TEST(MixerAdapter, IsBusyUntilTheChipRuns)
{
    MixerBench bench;
    bench.snapshot.publish({.state = dsp::DspState::Booting});
    EXPECT_TRUE(busyWithNothingSent(bench, kTrimChange));
}

/// Every kind of request goes to a running chip.
// uses-cert: stamp GOLD CC21-D38A-5B67-28B5
TEST(MixerAdapter, TakesEveryRequestOfARunningChip)
{
    for (const MixerChange& change : kOneOfEachKind) {
        MixerBench bench;
        runMuted(bench);
        ScriptedDsp chip{bench.mailbox};
        EXPECT_TRUE(bench.mixer.apply(std::vector<MixerChange>{change}));
        EXPECT_EQ(chip.commands().size(), 1);
    }
}

/// A full queue is busy.
// uses-cert: stamp GOLD 72A6-C1A9-FAD0-D923
TEST(MixerAdapter, TellsAFullQueue)
{
    MixerBench bench;
    bench.run();
    while (bench.mailbox.submit(dsp::Mute{})) {
    }
    EXPECT_EQ(bench.mixer.apply(kTrimChange).error(),
              MixerRefusal::Busy);
}

/// A supply gone meanwhile is told as such.
// uses-cert: stamp GOLD 97A7-84D6-E734-E752
TEST(MixerAdapter, TellsASupplyLostWhileSending)
{
    MixerBench bench;
    bench.run();
    const ScriptedDsp chip{
        bench.mailbox, std::unexpected(dsp::DspError::NotPowered)};
    EXPECT_EQ(bench.mixer.apply(kTrimChange).error(),
              MixerRefusal::AnalogOff);
}

/// A command refused by the gate tells the reason of the hold.
// NOLINTNEXTLINE
// uses-cert: stamp GOLD 9F05-249D-9AA7-8362
TEST(MixerAdapter, TellsWhyTheSoundIsHeld)
{
    constexpr std::array kTold{
        std::pair{dsp::DspError::HeldStopping,
                  MixerRefusal::HeldStopping},
        std::pair{dsp::DspError::HeldSleepFade,
                  MixerRefusal::HeldSleepFade},
        std::pair{dsp::DspError::HeldDspDownload,
                  MixerRefusal::HeldDspDownload},
        std::pair{dsp::DspError::HeldOta, MixerRefusal::HeldOta},
        std::pair{dsp::DspError::HeldRestart,
                  MixerRefusal::HeldRestart},
        std::pair{dsp::DspError::HeldStandby,
                  MixerRefusal::HeldStandby}};
    for (const auto& [cause, told] : kTold) {
        MixerBench bench;
        bench.run();
        const ScriptedDsp chip{bench.mailbox, std::unexpected(cause)};
        EXPECT_EQ(bench.mixer.apply(kTrimChange).error(),
                  told);
    }
}

/// The mixer gives the mute of the source the wait of a switch, as the mute
/// of the services does.
// uses-cert: stamp GOLD F854-B178-C818-FEA1
TEST(MixerAdapter, AMuteWaitsTheSwitchTime)
{
    MixerBench bench;
    bench.run();
    const ScriptedDsp chip{bench.mailbox, dsp_ports::test::Outcome(),
                           dsp_ports::test::kPastSoundWait};
    EXPECT_TRUE(bench.mixer.apply(std::vector<MixerChange>{
        mix::SetInputMute{MixerInput::Radio, MuteState::Muted}}));
}

/// The other commands keep the wait of a change of the sound.
// uses-cert: stamp GOLD FF98-4A0C-6D68-F5E6
TEST(MixerAdapter, ATrimWaitsTheSoundTime)
{
    MixerBench bench;
    bench.run();
    const ScriptedDsp chip{bench.mailbox, dsp_ports::test::Outcome(),
                           dsp_ports::test::kPastSoundWait};
    EXPECT_FALSE(bench.mixer.apply(kTrimChange));
}
