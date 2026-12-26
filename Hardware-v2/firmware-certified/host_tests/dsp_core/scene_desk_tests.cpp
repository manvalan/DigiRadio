// uses-cert: stamp-file GOLD 3051-3096-D16B-0A18
/// @file
/// Host tests of the commands on the sound that plays.

#include <array>
#include <variant>

#include <gtest/gtest.h>

#include "chip_scene.hpp"
#include "desk_bench.hpp"
#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "mix_desk_test_constants.hpp"
#include "mixing_bench.hpp"

namespace {

using namespace dsp::test;
using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::mixer::FactoryScene;
using dsp::mixer::OutputPower;
namespace scene = dsp::mixer::scene;

/// The desk of the scenes over a chip playing the radio.
// uses-cert: stamp GOLD F790-D579-C4C3-29D9
struct SceneDeskBench : DeskBench {
    // uses-cert: stamp GOLD 9839-BBC4-164B-5495
    SceneDeskBench() { preload(chip.bus, radio()); }

    // uses-cert: stamp GOLD 53ED-E355-65F9-2EA3
    static dsp::mixer::MixScene radio()
    {
        return dsp::mixer::factoryScene(FactoryScene::Radio);
    }

    /// Applies the factory scene.
    // uses-cert: stamp GOLD 4FC1-AB36-9ADB-3F6A
    std::expected<void, dsp::DspError> recall(FactoryScene which)
    {
        return mixing.scenes.run(dsp::mixer::RecallScene{
            which, dsp::mixer::factoryScene(which)});
    }

    /// Changes one thing.
    // uses-cert: stamp GOLD CB6A-9D50-BAF5-E981
    std::expected<void, dsp::DspError> edit(scene::SceneChange change)
    {
        return mixing.scenes.run(dsp::mixer::EditScene{{change}});
    }

    dsp::FeatureApplier features{banks};
    MixingBench mixing{{chip.safeload, chip.bus, chip.delay, desk, features,
                        banks, inputs}};
};

/// The Bluetooth scene as a restore leaves it: the optical output, not
/// wished on, is muted.
// uses-cert: stamp GOLD C471-6D93-D388-3E79
dsp::mixer::MixScene restorableScene()
{
    const auto scene =
        dsp::mixer::factoryScene(FactoryScene::Bluetooth);
    dsp::mixer::OutputStrip optical = scene.output(MixerOutput::Toslink);
    optical.mute = dsp::MuteState::Muted;
    return *scene.withOutput(MixerOutput::Toslink, optical);
}

}  // namespace

// uses-cert: stamp GOLD 0066-1A11-2B0C-61F4
TEST(SceneDesk, ARecalledSceneIsNamedUntilAStripMoves)
{
    SceneDeskBench bench;
    ASSERT_TRUE(bench.recall(FactoryScene::Bluetooth));
    auto playing = bench.mixing.scenes.playing();
    EXPECT_EQ(playing.named,
              dsp::mixer::SceneId{FactoryScene::Bluetooth});
    ASSERT_TRUE(bench.edit(scene::SetInputMute{
        MixerInput::Bluetooth, dsp::MuteState::Muted}));
    playing = bench.mixing.scenes.playing();
    EXPECT_FALSE(playing.named.has_value());
    EXPECT_EQ(playing.listening, MixerInput::Radio);
}

// uses-cert: stamp GOLD 86DE-6111-0D0E-685C
TEST(SceneDesk, ARecalledSceneReachesTheChip)
{
    SceneDeskBench bench;
    ASSERT_TRUE(bench.recall(FactoryScene::RadioPlusPhone));
    const auto wanted =
        dsp::mixer::factoryScene(FactoryScene::RadioPlusPhone);
    auto held = heldLike(bench.chip.bus, wanted);
    EXPECT_EQ(held, cellsOf(wanted));
}

// uses-cert: stamp GOLD 333E-35EA-BA0B-6B3B
TEST(SceneDesk, AFailedSceneLeavesTheOneThatPlayed)
{
    SceneDeskBench bench;
    bench.chip.bus.failOnCall(kMixFailingTransfer);
    ASSERT_FALSE(bench.recall(FactoryScene::Bluetooth));
    EXPECT_EQ(bench.mixing.scenes.playing().scene, bench.radio());
    EXPECT_EQ(heldLike(bench.chip.bus, bench.radio()),
              cellsOf(bench.radio()));
}

/// A restore that fails on the bus keeps what was wanted: the next download
/// brings that back, not the program's own scene.
// uses-cert: stamp GOLD 0B54-6638-5617-9684
TEST(SceneDesk, AFailedRestoreKeepsTheSceneForTheNextDownload)
{
    SceneDeskBench bench;
    const auto wanted = restorableScene();
    bench.desk.adopt(wanted);
    bench.chip.bus.failOnCall(1);
    ASSERT_FALSE(bench.mixing.scenes.restore());
    ASSERT_TRUE(bench.mixing.scenes.restore());
    EXPECT_EQ(bench.mixing.scenes.playing().scene, wanted);
}

// uses-cert: stamp GOLD 6088-B9BB-1A2B-EB0B
TEST(SceneDesk, TheLevelOfTheSpeakerIsNotAStripToEdit)
{
    SceneDeskBench bench;
    const auto done = bench.edit(scene::SetOutputLevel{
        MixerOutput::BtSpeaker, stripGain(kMixLoweredLevel)});
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::BadArgument);
    EXPECT_TRUE(bench.chip.bus.writes().empty());
}

// uses-cert: stamp GOLD 4464-7ADC-BC61-AF0D
TEST(SceneDesk, AnOutputThatIsAlwaysOnCannotBeSwitchedOff)
{
    SceneDeskBench bench;
    const auto done = bench.edit(
        scene::SetOutputPower{MixerOutput::Esp32, OutputPower::Off});
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::BadArgument);
}

// uses-cert: stamp GOLD 3F01-BACF-A64C-64B0
TEST(SceneDesk, ThePowerAskedOfTheOpticalOutputIsRemembered)
{
    SceneDeskBench bench;
    ASSERT_TRUE(bench.edit(
        scene::SetOutputPower{MixerOutput::Toslink, OutputPower::On}));
    EXPECT_EQ(bench.mixing.scenes.playing().optical.wanted, OutputPower::On);
    ASSERT_TRUE(bench.recall(FactoryScene::Bluetooth));
    const auto playing = bench.mixing.scenes.playing();
    EXPECT_EQ(playing.optical.wanted, OutputPower::On);
    EXPECT_EQ(playing.scene.output(MixerOutput::Toslink).power,
              OutputPower::On);
}

// uses-cert: stamp GOLD B42F-5C0C-E096-887E
TEST(SceneDesk, ACurveOfAPresetKeepsItsName)
{
    SceneDeskBench bench;
    const auto rock = dsp::factoryCurve(dsp::FactoryPreset::Rock);
    ASSERT_TRUE(bench.mixing.scenes.run(
        dsp::mixer::ShapeEq{rock, dsp::FactoryPreset::Rock}));
    const auto playing = bench.mixing.scenes.playing();
    EXPECT_EQ(playing.curve, rock);
    EXPECT_EQ(playing.preset, dsp::PresetId{dsp::FactoryPreset::Rock});
}

// uses-cert: stamp GOLD 1E91-6B4A-E6DD-590E
TEST(SceneDesk, ASourceChangeAfterASceneIsACustomScene)
{
    SceneDeskBench bench;
    ASSERT_TRUE(bench.mixing.scenes.listen(dsp::SourceIndex::Esp32));
    EXPECT_FALSE(bench.mixing.scenes.playing().named.has_value());
    ASSERT_TRUE(bench.mixing.scenes.listen(dsp::SourceIndex::Radio));
    EXPECT_EQ(bench.mixing.scenes.playing().named,
              dsp::mixer::SceneId{FactoryScene::Radio});
}

/// Nothing reaches the chip for a scene that opens a forbidden input.
// uses-cert: stamp GOLD 1F9E-84FE-FF11-94AB
TEST(SceneDesk, ASceneThatOpensAForbiddenInputWritesNothing)
{
    SceneDeskBench bench;
    bench.mixing.available.forbidden = MixerInput::Bluetooth;
    const auto before = bench.chip.bus.writes().size();
    const auto done = bench.recall(FactoryScene::Bluetooth);
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), dsp::DspError::BadArgument);
    EXPECT_EQ(bench.chip.bus.writes().size(), before);
    EXPECT_EQ(bench.mixing.scenes.playing().scene, bench.radio());
}

// uses-cert: stamp GOLD F7DE-7433-B1A1-27ED
TEST(SceneDesk, AnEditThatOpensAForbiddenInputWritesNothing)
{
    SceneDeskBench bench;
    bench.mixing.available.forbidden = MixerInput::Bluetooth;
    const auto before = bench.chip.bus.writes().size();
    ASSERT_FALSE(bench.edit(scene::SetInputLevel{
        MixerInput::Bluetooth, stripGain(kMixLoweredLevel)}));
    EXPECT_EQ(bench.chip.bus.writes().size(), before);
}
