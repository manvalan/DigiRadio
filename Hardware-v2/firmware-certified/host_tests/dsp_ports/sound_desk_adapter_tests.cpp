// uses-cert: stamp-file GOLD 0182-0819-5E35-6F19
/// @file
/// Host tests of the ports of the v6 sound over the DSP task.

#include <gtest/gtest.h>

#include <vector>

#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp_ports_test_constants.hpp"
#include "scripted_dsp.hpp"
#include "sound_desk_bench.hpp"

namespace {

using api::SoundRefusal;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp_ports::test::kAskedDelayMs;
using dsp_ports::test::kAskedInput;
using dsp_ports::test::kAskedVolume;
using dsp_ports::test::kShownVolume;
using dsp_ports::test::ScriptedDsp;
using dsp_ports::test::SoundDeskBench;
namespace mix = dsp::mixer;

const auto kSlot = *mix::UserSceneSlot::make(1);
const auto kPresetSlot = *dsp::UserPresetSlot::make(0);

// uses-cert: stamp GOLD C475-7E32-B68E-1A65
mix::scene::SceneChange inputChange()
{
    return mix::scene::SetInputLevel{
        MixerInput::Esp32, *mix::ChannelGain::make(kAskedInput)};
}

// uses-cert: stamp GOLD D19F-5432-0E4D-6E07
mix::scene::SceneChange speakerChange()
{
    return mix::scene::SetOutputLevel{
        MixerOutput::BtSpeaker, *mix::ChannelGain::make(kAskedVolume)};
}

// uses-cert: stamp GOLD C977-4254-DEE0-1EA0
std::vector<mix::MixCommand> mixCommands(
    const std::vector<dsp::AudioCommand>& commands)
{
    std::vector<mix::MixCommand> found;
    for (const dsp::AudioCommand& command : commands) {
        if (const auto* mixing = std::get_if<mix::MixCommand>(&command)) {
            found.push_back(*mixing);
        }
    }
    return found;
}

// uses-cert: stamp GOLD F422-8A22-1FC2-56B6
api::OutputChange delayOnly()
{
    return {std::nullopt, std::nullopt,
            *dsp::ToslinkDelay::make(
                std::chrono::milliseconds{kAskedDelayMs})};
}

/// Publishes that the preset plays.
// uses-cert: stamp GOLD E66C-89EC-E377-2324
void publishPlaying(SoundDeskBench& bench, dsp::FactoryPreset preset)
{
    auto playing = playingOf(bench.side.link);
    playing.curve = dsp::factoryCurve(preset);
    playing.preset = preset;
    bench.side.snapshot.publishSound(playing);
}

}  // namespace

// uses-cert: stamp GOLD BEB6-6802-873B-DC5D
TEST(SceneMixerAdapter, ShowsTheVolumeOnTheSpeaker)
{
    SoundDeskBench bench;
    bench.run();
    const auto view = bench.mixer.view();
    EXPECT_EQ(view.scene.output(MixerOutput::BtSpeaker).level.value(),
              kShownVolume);
    EXPECT_EQ(view.active,
              api::ActiveScene{mix::SceneId{mix::FactoryScene::Radio}});
}

// uses-cert: stamp GOLD 021B-993A-1FCD-3AE5
TEST(SceneMixerAdapter, SplitsTheVolumeFromTheStrips)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox};
    const std::vector changes{speakerChange(), inputChange()};
    EXPECT_TRUE(bench.mixer.apply(changes));
    EXPECT_EQ(bench.speaker.level, kAskedVolume);
    const auto sent = mixCommands(chip.commands());
    ASSERT_EQ(sent.size(), 1U);
    EXPECT_EQ(std::get<mix::EditScene>(sent[0]).changes.size(), 1U);
}

// uses-cert: stamp GOLD F4B0-F868-7D7D-0701
TEST(SceneMixerAdapter, PutsTheVolumeBackWhenTheStripsFail)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox,
        std::unexpected(dsp::DspError::Busy)};
    const std::vector changes{speakerChange(), inputChange()};
    EXPECT_EQ(bench.mixer.apply(changes).error(), SoundRefusal::Busy);
    EXPECT_EQ(bench.speaker.level, kShownVolume);
}

/// What a held sound closed stays closed: the lowering is not undone.
// uses-cert: stamp GOLD BCEA-6887-3C41-026C
TEST(SceneMixerAdapter, KeepsALoweringWhenAHeldSoundRefusesTheStrips)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox,
        std::unexpected(dsp::DspError::HeldOta)};
    const std::vector changes{speakerChange(), inputChange()};
    EXPECT_EQ(bench.mixer.apply(changes).error(), SoundRefusal::HeldOta);
    EXPECT_EQ(bench.speaker.level, kAskedVolume);
}

/// The task closes what closes: the strips still go to it.
// uses-cert: stamp GOLD 79B8-3CF4-FC00-126F
TEST(SceneMixerAdapter, SendsTheStripsOfARequestWhoseRaiseIsHeld)
{
    SoundDeskBench bench;
    bench.run();
    bench.speaker.refusal = dsp::MixerRefusal::HeldStandby;
    ScriptedDsp chip{bench.side.mailbox};
    const std::vector changes{speakerChange(), inputChange()};
    EXPECT_EQ(bench.mixer.apply(changes).error(),
              SoundRefusal::HeldStandby);
    EXPECT_EQ(mixCommands(chip.commands()).size(), 1U);
}

/// Any other refusal of the volume ends the request.
// uses-cert: stamp GOLD 245A-E20C-2F0B-B568
TEST(SceneMixerAdapter, SendsNoStripsWhenTheVolumeFails)
{
    SoundDeskBench bench;
    bench.run();
    bench.speaker.refusal = dsp::MixerRefusal::Busy;
    ScriptedDsp chip{bench.side.mailbox};
    const std::vector changes{speakerChange(), inputChange()};
    EXPECT_EQ(bench.mixer.apply(changes).error(), SoundRefusal::Busy);
    EXPECT_TRUE(chip.commands().empty());
}

// uses-cert: stamp GOLD ECD3-13BE-8336-881E
TEST(SceneMixerAdapter, RefusesToPowerOffAFixedOutput)
{
    SoundDeskBench bench;
    bench.run();
    const std::vector<mix::scene::SceneChange> changes{
        speakerChange(), mix::scene::SetOutputPower{
            MixerOutput::Esp32, mix::OutputPower::Off}};
    EXPECT_EQ(bench.mixer.apply(changes).error(), SoundRefusal::AlwaysOn);
    EXPECT_TRUE(bench.speaker.asked.empty());
}

// uses-cert: stamp GOLD 1CA1-B1F0-5570-C276
TEST(SceneMixerAdapter, AsksNothingWithoutTheSupply)
{
    SoundDeskBench bench;
    const std::vector changes{inputChange()};
    EXPECT_EQ(bench.mixer.apply(changes).error(), SoundRefusal::AnalogOff);
}

// uses-cert: stamp GOLD A4F8-19C7-2E85-CA12
TEST(SceneMixerAdapter, SavesRecallsAndEmptiesASlot)
{
    SoundDeskBench bench;
    bench.run();
    EXPECT_EQ(bench.mixer.recall(kSlot).error(), SoundRefusal::UnknownScene);
    EXPECT_TRUE(bench.mixer.save(kSlot));
    EXPECT_EQ(bench.mixer.scenes().user[0], api::SlotUse::Used);
    ScriptedDsp chip{bench.side.mailbox};
    EXPECT_TRUE(bench.mixer.recall(kSlot));
    EXPECT_TRUE(bench.mixer.clear(kSlot));
    EXPECT_EQ(bench.mixer.clear(kSlot).error(), SoundRefusal::UnknownScene);
    const auto sent = mixCommands(chip.commands());
    ASSERT_EQ(sent.size(), 1U);
    EXPECT_TRUE(std::holds_alternative<mix::RecallScene>(sent[0]));
}

// uses-cert: stamp GOLD 2EDC-8305-2742-9C28
TEST(SceneMixerAdapter, ReportsAFailedSave)
{
    SoundDeskBench bench;
    bench.run();
    bench.side.flash.state().writeFailure = svc::StoreError::WriteFailed;
    EXPECT_EQ(bench.mixer.save(kSlot).error(), SoundRefusal::StoreFailed);
}

// uses-cert: stamp GOLD BFB2-0241-407E-2AA8
TEST(EqualizerAdapter, SendsThePresetWithItsName)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox};
    EXPECT_TRUE(bench.equalizer.recall(dsp::FactoryPreset::Voice));
    const auto sent = mixCommands(chip.commands());
    ASSERT_EQ(sent.size(), 1U);
    const auto& shape = std::get<mix::ShapeEq>(sent[0]);
    EXPECT_EQ(shape.preset,
              std::optional<dsp::PresetId>{dsp::FactoryPreset::Voice});
    EXPECT_EQ(shape.curve, dsp::factoryCurve(dsp::FactoryPreset::Voice));
}

// uses-cert: stamp GOLD 6C7A-4EE2-59F5-F446
TEST(EqualizerAdapter, ALateCurveThatPlaysSucceeds)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox, dsp_ports::test::Outcome(),
        dsp_ports::test::kPastCurveWait,
        [&bench] { publishPlaying(bench, dsp::FactoryPreset::Voice); }};
    EXPECT_TRUE(bench.equalizer.recall(dsp::FactoryPreset::Voice));
}

// uses-cert: stamp GOLD 9651-C379-70EE-533C
TEST(EqualizerAdapter, ALateCurveThatDoesNotPlayFails)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox,
        std::unexpected(dsp::DspError::ReadbackMismatch),
        dsp_ports::test::kPastCurveWait};
    EXPECT_EQ(bench.equalizer.recall(dsp::FactoryPreset::Voice),
              std::unexpected(SoundRefusal::WriteFailed));
}

/// The same curve playing under another name is not the preset asked for.
// uses-cert: stamp GOLD 1017-E934-17DF-B244
TEST(EqualizerAdapter, ALateCurveUnderAnotherPresetIsNotConfirmed)
{
    SoundDeskBench bench;
    bench.run();
    auto playing = playingOf(bench.side.link);
    playing.curve = dsp::factoryCurve(dsp::FactoryPreset::Voice);
    playing.preset = dsp::FactoryPreset::Night;
    bench.side.snapshot.publishSound(playing);
    ScriptedDsp chip{bench.side.mailbox,
        std::unexpected(dsp::DspError::ReadbackMismatch),
        dsp_ports::test::kPastCurveWait};
    EXPECT_EQ(bench.equalizer.recall(dsp::FactoryPreset::Voice),
              std::unexpected(SoundRefusal::WriteFailed));
}

/// A limit: the published sound has no trace of one command, so a curve
/// already playing before it cannot tell whether a late command failed.
// uses-cert: stamp GOLD 6068-46B3-6E4A-B624
TEST(EqualizerAdapter, ACurveAlreadyPlayingHidesALateFailure)
{
    SoundDeskBench bench;
    bench.run();
    publishPlaying(bench, dsp::FactoryPreset::Voice);
    ScriptedDsp chip{bench.side.mailbox,
        std::unexpected(dsp::DspError::ReadbackMismatch),
        dsp_ports::test::kPastCurveWait};
    EXPECT_TRUE(bench.equalizer.recall(dsp::FactoryPreset::Voice));
}

// uses-cert: stamp GOLD 464D-E6EC-837B-883E
TEST(EqualizerAdapter, KeepsTheCurveUnderAName)
{
    SoundDeskBench bench;
    bench.run();
    const auto name = *dsp::PresetName::make("Cucina");
    EXPECT_TRUE(bench.equalizer.save(kPresetSlot, name));
    EXPECT_EQ(bench.equalizer.view().user[0], std::optional{name});
    EXPECT_TRUE(bench.equalizer.clear(kPresetSlot));
    EXPECT_EQ(bench.equalizer.recall(kPresetSlot).error(),
              SoundRefusal::UnknownPreset);
}

// uses-cert: stamp GOLD BC60-EC64-7C7C-A057
TEST(OutputsAdapter, KeepsTheDelayItWrote)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox};
    EXPECT_TRUE(bench.outputs.apply(MixerOutput::Toslink, delayOnly()));
    EXPECT_EQ(bench.outputs.view(MixerOutput::Toslink).delay,
              std::chrono::milliseconds{kAskedDelayMs});
    EXPECT_EQ(chip.commands().size(), 1U);
}

// uses-cert: stamp GOLD CBBD-E6EF-D498-25BF
TEST(OutputsAdapter, KeepsNothingTheChipRefused)
{
    SoundDeskBench bench;
    bench.run();
    ScriptedDsp chip{bench.side.mailbox,
        std::unexpected(dsp::DspError::HeldRestart)};
    EXPECT_EQ(bench.outputs.apply(MixerOutput::Toslink, delayOnly()).error(),
              SoundRefusal::HeldRestart);
    EXPECT_EQ(bench.outputs.view(MixerOutput::Toslink).delay,
              std::chrono::milliseconds{0});
}

// uses-cert: stamp GOLD 2D36-5237-6459-D81F
TEST(OutputsAdapter, WritesNothingWithoutTheSupply)
{
    SoundDeskBench bench;
    EXPECT_EQ(bench.outputs.apply(MixerOutput::Toslink, delayOnly()).error(),
              SoundRefusal::AnalogOff);
    EXPECT_EQ(bench.side.flash.state().writes, 0U);
}
