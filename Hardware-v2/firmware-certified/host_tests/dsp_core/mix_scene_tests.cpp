// uses-cert: stamp-file GOLD 07B6-DF7E-E4E9-BA93
/// @file
/// Host tests of the scene of the v6 mixer and of the factory scenes.

#include <gtest/gtest.h>

#include "dsp/factory_scenes.hpp"
#include "mix_scene_test_constants.hpp"

namespace {

using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::ChannelGain;
using dsp::mixer::FactoryScene;
using dsp::mixer::InputStrip;
using dsp::mixer::MixScene;
using dsp::mixer::OutputPower;
using dsp::mixer::OutputStrip;
using dsp::mixer::SceneError;
using dsp::mixer::StereoRouting;

constexpr std::array kInputs{MixerInput::Radio, MixerInput::Bluetooth,
                             MixerInput::Esp32};

constexpr InputStrip kOpen{ChannelGain::fixed(dsp::test::kGainUnity),
                           MuteState::Passing};
constexpr InputStrip kShut{dsp::mixer::kClosedChannel, MuteState::Passing};
constexpr InputStrip kMuted{ChannelGain::fixed(dsp::test::kGainUnity),
                            MuteState::Muted};

/// The radio scene of the factory.
// uses-cert: stamp GOLD AD25-2852-BBD4-DBCE
MixScene radioScene()
{
    return dsp::mixer::factoryScene(FactoryScene::Radio);
}

/// The strip with its power off.
// uses-cert: stamp GOLD 1AC9-3FA9-0F1A-09EC
OutputStrip poweredOff(OutputStrip strip)
{
    strip.power = OutputPower::Off;
    return strip;
}

/// Expects the inputs of the factory scene to be as listed.
// uses-cert: stamp GOLD A892-C9EE-DABF-537F
void expectInputs(FactoryScene which,
                  const std::array<InputStrip, dsp::kMixerStripCount>& want)
{
    const MixScene scene = dsp::mixer::factoryScene(which);
    for (const auto input : kInputs) {
        EXPECT_EQ(scene.input(input), want[static_cast<std::size_t>(input)]);
    }
}

/// Expects the factory outputs: all at unity, only the optical one off.
// uses-cert: stamp GOLD 1FB1-6817-E441-AD8B
void expectFactoryOutputs(const MixScene& scene)
{
    const OutputStrip on{ChannelGain::fixed(dsp::test::kGainUnity),
                         MuteState::Passing, StereoRouting::Stereo,
                         OutputPower::On};
    EXPECT_EQ(scene.output(MixerOutput::BtSpeaker), on);
    EXPECT_EQ(scene.output(MixerOutput::Esp32), on);
    EXPECT_EQ(scene.output(MixerOutput::Toslink), poweredOff(on));
}

}  // namespace

/// Each factory scene opens its own inputs and closes the others.
// uses-cert: stamp GOLD FDCB-082A-F9CC-017C
TEST(MixFactoryScene, OpensItsInputs)
{
    expectInputs(FactoryScene::Radio, {kOpen, kShut, kShut});
    expectInputs(FactoryScene::Bluetooth, {kShut, kOpen, kShut});
    expectInputs(FactoryScene::WebRadio, {kShut, kShut, kOpen});
    expectInputs(FactoryScene::RadioPlusPhone, {kOpen, kOpen, kShut});
}

/// Every factory scene has the optical output off.
// uses-cert: stamp GOLD C17B-8286-6281-A7C4
TEST(MixFactoryScene, OutputsAreTheSameEverywhere)
{
    expectFactoryOutputs(radioScene());
    expectFactoryOutputs(
        dsp::mixer::factoryScene(FactoryScene::Bluetooth));
    expectFactoryOutputs(dsp::mixer::factoryScene(FactoryScene::WebRadio));
    expectFactoryOutputs(
        dsp::mixer::factoryScene(FactoryScene::RadioPlusPhone));
}

/// A scene can be rebuilt from its own parts.
// uses-cert: stamp GOLD 0A96-2C14-2A98-2317
TEST(MixScene, MakeAcceptsValidParts)
{
    const auto made = MixScene::make(radioScene().parts());
    ASSERT_TRUE(made.has_value());
    EXPECT_EQ(*made, radioScene());
}

/// The speaker and the ESP32 outputs cannot be switched off.
// uses-cert: stamp GOLD 677C-E8D2-95C4-B34D
TEST(MixScene, OnlyToslinkMayBeOff)
{
    const MixScene scene = radioScene();
    for (const auto output : {MixerOutput::BtSpeaker, MixerOutput::Esp32}) {
        const auto changed = scene.withOutput(
            output, poweredOff(scene.output(output)));
        EXPECT_EQ(changed.error(), SceneError::OutputAlwaysOn);
    }
}

/// The optical output goes on and off.
// uses-cert: stamp GOLD 2835-0B4E-2EBF-9622
TEST(MixScene, ToslinkSwitches)
{
    const MixScene scene = radioScene();
    OutputStrip strip = scene.output(MixerOutput::Toslink);
    strip.power = OutputPower::On;
    const auto on = scene.withOutput(MixerOutput::Toslink, strip);
    ASSERT_TRUE(on.has_value());
    EXPECT_EQ(on->output(MixerOutput::Toslink), strip);
    EXPECT_NE(*on, scene);
}

/// Parts that switch off a fixed output make no scene.
// uses-cert: stamp GOLD 814F-C181-2B70-95CC
TEST(MixScene, MakeRefusesAnOutputOff)
{
    auto parts = radioScene().parts();
    auto& speaker =
        parts.outputs[static_cast<std::size_t>(MixerOutput::BtSpeaker)];
    speaker.power = OutputPower::Off;
    EXPECT_EQ(MixScene::make(parts).error(), SceneError::OutputAlwaysOn);
}

/// Another input gives another scene and leaves this one alone.
// uses-cert: stamp GOLD 5C7A-2E0E-F253-893A
TEST(MixScene, WithInputCopies)
{
    const MixScene scene = radioScene();
    const InputStrip other{ChannelGain::fixed(dsp::test::kGainOther),
                           MuteState::Muted};
    const MixScene changed = scene.withInput(MixerInput::Esp32, other);
    EXPECT_EQ(changed.input(MixerInput::Esp32), other);
    EXPECT_EQ(changed.input(MixerInput::Radio), kOpen);
    EXPECT_EQ(scene, radioScene());
    EXPECT_NE(changed, scene);
}

/// An input is open when it is neither muted nor closed.
// uses-cert: stamp GOLD 92F1-0B1C-07F0-B2AA
TEST(MixScene, CountsOpenInputs)
{
    const MixScene none = radioScene().withInput(MixerInput::Radio, kMuted);
    const MixScene all = radioScene()
                             .withInput(MixerInput::Bluetooth, kOpen)
                             .withInput(MixerInput::Esp32, kOpen);
    EXPECT_EQ(none.openInputs().value(), dsp::test::kNoOpenInput);
    EXPECT_EQ(radioScene().openInputs().value(), dsp::test::kOneOpenInput);
    EXPECT_EQ(dsp::mixer::factoryScene(FactoryScene::RadioPlusPhone)
                  .openInputs()
                  .value(),
              dsp::test::kTwoOpenInputs);
    EXPECT_EQ(all.openInputs().value(), dsp::test::kThreeOpenInputs);
}
