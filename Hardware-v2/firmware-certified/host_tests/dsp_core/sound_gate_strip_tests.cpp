// uses-cert: stamp-file GOLD BB73-80D4-3920-49E5
/// @file
/// Host tests of the gate of the sound over the changes of the strips of
/// program v6: what passes, what is kept of a mixed one and what the DSP
/// task carries out.

#include <gtest/gtest.h>

#include <optional>
#include <variant>

#include "dsp/factory_presets.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/sound_gate.hpp"
#include "mix_desk_test_constants.hpp"
#include "sound_gate_constants.hpp"
#include "strip_bench.hpp"
#include "task_bench.hpp"

namespace {

using dsp::DspError;
using dsp::HoldReason;
using dsp::test::TaskBench;
using dsp::test::kGateNow;

/// A chip at kGateNow with neither the mixer nor the strips known.
// uses-cert: stamp GOLD 0571-560B-4370-1DDF
dsp::HeldLevels heldNow()
{
    return {dsp::ChipVolume{kGateNow}, std::nullopt, std::nullopt};
}

}  // namespace

namespace {

namespace scene = dsp::mixer::scene;

/// An edit of one change.
// uses-cert: stamp GOLD 4482-BACD-B939-75B2
dsp::AudioCommand editOf(scene::SceneChange change)
{
    return dsp::mixer::MixCommand{dsp::mixer::EditScene{{change}}};
}

/// A mute of the radio, which closes, and a new routing, which may not.
// uses-cert: stamp GOLD A516-7257-B2A7-760E
dsp::AudioCommand mixedEdit()
{
    return dsp::mixer::MixCommand{dsp::mixer::EditScene{{
        scene::SetOutputRouting{
            dsp::MixerOutput::Esp32, dsp::mixer::StereoRouting::Mono},
        scene::SetInputMute{
            dsp::MixerInput::Radio, dsp::MuteState::Muted}}}};
}

/// Whether the command opens over the radio scene.
// uses-cert: stamp GOLD 73FE-FA88-5DB6-A0C7
bool opensOverRadio(const dsp::AudioCommand& command)
{
    const auto playing =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
    return dsp::opensSound(command,
        {dsp::ChipVolume{kGateNow}, std::nullopt, playing});
}

}  // namespace

// uses-cert: stamp GOLD 4E4C-1BD8-DFB6-FD99
TEST(SoundGate, ChangesOfStripsThatOnlyCloseOrLowerPass)
{
    const auto lower = dsp::test::stripGain(dsp::test::kMixLoweredLevel);
    for (const scene::SceneChange& change :
         {scene::SceneChange{scene::SetInputMute{dsp::MixerInput::Radio,
                                                 dsp::MuteState::Muted}},
          scene::SceneChange{scene::SetOutputMute{dsp::MixerOutput::Esp32,
                                                  dsp::MuteState::Muted}},
          scene::SceneChange{scene::SetOutputPower{
              dsp::MixerOutput::Toslink, dsp::mixer::OutputPower::Off}},
          scene::SceneChange{scene::SetInputLevel{dsp::MixerInput::Radio,
                                                  lower}},
          scene::SceneChange{scene::SetOutputLevel{dsp::MixerOutput::Esp32,
                                                   lower}}}) {
        EXPECT_FALSE(opensOverRadio(editOf(change))) << change.index();
    }
}

// uses-cert: stamp GOLD 8286-0076-E7EB-0F71
TEST(SoundGate, ChangesOfStripsThatOpenOrRaiseDoNot)
{
    const auto higher = dsp::test::stripGain(dsp::test::kMixRaisedLevel);
    for (const scene::SceneChange& change :
         {scene::SceneChange{scene::SetInputMute{dsp::MixerInput::Radio,
                                                 dsp::MuteState::Passing}},
          scene::SceneChange{scene::SetOutputMute{
              dsp::MixerOutput::Esp32, dsp::MuteState::Passing}},
          scene::SceneChange{scene::SetOutputPower{
              dsp::MixerOutput::Toslink, dsp::mixer::OutputPower::On}},
          scene::SceneChange{scene::SetInputLevel{dsp::MixerInput::Radio,
                                                  higher}},
          scene::SceneChange{scene::SetOutputRouting{
              dsp::MixerOutput::Esp32, dsp::mixer::StereoRouting::Mono}}}) {
        EXPECT_TRUE(opensOverRadio(editOf(change))) << change.index();
    }
}

// uses-cert: stamp GOLD 5797-1B76-C44E-6F88
TEST(SoundGate, ASceneACurveAndACorrectionAreOpenings)
{
    const auto radio = dsp::mixer::FactoryScene::Radio;
    EXPECT_TRUE(opensOverRadio(dsp::mixer::MixCommand{
        dsp::mixer::RecallScene{radio, dsp::mixer::factoryScene(radio)}}));
    EXPECT_TRUE(opensOverRadio(dsp::mixer::MixCommand{dsp::mixer::ShapeEq{
        dsp::factoryCurve(dsp::FactoryPreset::Neutral), std::nullopt}}));
    EXPECT_TRUE(opensOverRadio(dsp::mixer::MixCommand{
        dsp::mixer::LoadCorrection{dsp::SpeakerCorrection::flat(
            dsp::MixerOutput::Toslink)}}));
}

/// With the scene not known no change of level can be told a lowering.
// uses-cert: stamp GOLD 4750-6D3A-227B-56A0
TEST(SoundGate, ALevelOverAnUnknownSceneIsAnOpening)
{
    const auto lower = dsp::test::stripGain(dsp::test::kMixLoweredLevel);
    EXPECT_TRUE(dsp::opensSound(editOf(scene::SetInputLevel{
        dsp::MixerInput::Radio, lower}), heldNow()));
}

/// The task answers a mixer command of a held sound without touching the
/// bus.
// uses-cert: stamp GOLD C113-9210-8FB6-1E0D
TEST(SoundGate, TheTaskRefusesASceneWhileTheSoundIsHeld)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Stopping);
    const auto before = bench.board.bus.writes().size();
    const auto radio = dsp::mixer::FactoryScene::Radio;
    const auto done = bench.served(dsp::mixer::MixCommand{
        dsp::mixer::RecallScene{radio, dsp::mixer::factoryScene(radio)}});
    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), DspError::HeldStopping);
    EXPECT_EQ(bench.board.bus.writes().size(), before);
}

/// Of a mixed change of strips the gate keeps what only closes or lowers.
// uses-cert: stamp GOLD B687-0EB8-16EB-0B10
TEST(SoundGate, KeepsWhatClosesOfAMixedChange)
{
    const auto playing =
        dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio);
    const dsp::HeldLevels held{std::nullopt, std::nullopt, playing};
    const dsp::AudioCommand mixed = mixedEdit();

    const auto closing = dsp::closingPartOf(mixed, held);

    ASSERT_TRUE(closing);
    EXPECT_FALSE(dsp::opensSound(*closing, held));
    const auto& edit = std::get<dsp::mixer::EditScene>(
        std::get<dsp::mixer::MixCommand>(*closing));
    ASSERT_EQ(edit.changes.size(), 1);
    EXPECT_TRUE(
        std::holds_alternative<scene::SetInputMute>(edit.changes.front()));
}

/// Nothing is kept of a command that is no change of strips, nor of one
/// that only opens.
// uses-cert: stamp GOLD 0C22-12F0-2376-2618
TEST(SoundGate, KeepsNothingOfWhatOnlyOpens)
{
    const dsp::HeldLevels held = heldNow();
    EXPECT_FALSE(dsp::closingPartOf(dsp::Unmute{}, held));
    EXPECT_FALSE(dsp::closingPartOf(dsp::mixer::MixCommand{
        dsp::mixer::ShapeEq{dsp::factoryCurve(dsp::FactoryPreset::Neutral),
            std::nullopt}}, held));
    EXPECT_FALSE(dsp::closingPartOf(editOf(scene::SetInputMute{
        dsp::MixerInput::Radio, dsp::MuteState::Passing}), held));
}

/// The task carries out what closes, answers the held sound and leaves what
/// opens unmade.
// uses-cert: stamp GOLD 5727-6608-1223-8DCC
TEST(SoundGate, TheTaskCarriesOutWhatClosesOfAMixedChange)
{
    TaskBench bench;
    bench.task.tick();
    bench.hold.hold(HoldReason::Standby);

    const auto done = bench.served(mixedEdit());

    ASSERT_FALSE(done);
    EXPECT_EQ(done.error(), DspError::HeldStandby);
    const auto strips = bench.sound.mixing.scenes.playing().scene;
    EXPECT_EQ(strips.input(dsp::MixerInput::Radio).mute,
              dsp::MuteState::Muted);
    EXPECT_EQ(strips.output(dsp::MixerOutput::Esp32).routing,
              dsp::mixer::factoryScene(dsp::mixer::FactoryScene::Radio)
                  .output(dsp::MixerOutput::Esp32).routing);
}
