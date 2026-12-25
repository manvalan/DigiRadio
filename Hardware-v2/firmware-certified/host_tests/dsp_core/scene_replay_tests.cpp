// uses-cert: stamp-file GOLD C2FF-62D5-E078-7944
/// @file
/// Host tests that replay the steps of a change of scene on a stand-in for
/// the program.

#include <gtest/gtest.h>

#include <vector>

#include "scene_simulator.hpp"

namespace {

using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputPower;
using dsp::mixer::StereoRouting;
using namespace dsp::test;

constexpr std::array kInputs{MixerInput::Radio, MixerInput::Bluetooth,
                             MixerInput::Esp32};

/// The four factory scenes.
// uses-cert: stamp GOLD 4F7E-DB4E-B6F6-A4CD
std::vector<MixScene> factoryScenes()
{
    using dsp::mixer::factoryScene;
    return {factoryScene(FactoryScene::Radio),
            factoryScene(FactoryScene::Bluetooth),
            factoryScene(FactoryScene::WebRadio),
            factoryScene(FactoryScene::RadioPlusPhone)};
}

/// The scenes with that input both closed and open.
// uses-cert: stamp GOLD E84E-97A6-A5B2-2D39
std::vector<MixScene> withBoth(const std::vector<MixScene>& scenes,
                               MixerInput input)
{
    std::vector<MixScene> all;
    for (const MixScene& scene : scenes) {
        all.push_back(scene.withInput(
            input, {dsp::mixer::kClosedChannel, MuteState::Passing}));
        all.push_back(scene.withInput(
            input, {gainOf(kSceneUnity), MuteState::Passing}));
    }
    return all;
}

/// A scene for every set of open inputs.
// uses-cert: stamp GOLD 0229-7529-4CFC-0C05
std::vector<MixScene> everyOpenSet()
{
    std::vector<MixScene> scenes{radioScene()};
    for (const MixerInput input : kInputs) {
        scenes = withBoth(scenes, input);
    }
    return scenes;
}

/// Replays the change and expects room after every step and, at the end,
/// the program of the target scene.
// uses-cert: stamp GOLD 83C3-3A55-E503-9930
void expectReplay(const MixScene& from, const MixScene& to,
                  core::Level<core::ddB> level)
{
    const auto boost = boostOf(level);
    SimulatedProgram program = programOf(from, boost);
    for (const auto& step :
         dsp::mixer::scene::transition(from, to, boost)) {
        write(program, step);
        EXPECT_TRUE(hasRoom(program, boost));
    }
    EXPECT_EQ(program, programOf(to, boost));
}

/// A scene with the optical output on and every output changed.
// uses-cert: stamp GOLD 4D26-980B-E1F7-B2E4
MixScene busyScene()
{
    const OutputStrip strip{gainOf(kSceneSoft), MuteState::Passing,
                            StereoRouting::Mono, OutputPower::On};
    return radioScene()
        .withOutput(MixerOutput::BtSpeaker, strip)
        .and_then([&strip](const MixScene& scene) {
            return scene.withOutput(MixerOutput::Toslink, strip);
        })
        .value();
}

}  // namespace

/// Every pair of factory scenes ends in the target scene.
// uses-cert: stamp GOLD 09CD-497A-8D1A-7EC8
TEST(SceneReplay, BetweenTheFactoryScenes)
{
    for (const MixScene& from : factoryScenes()) {
        for (const MixScene& to : factoryScenes()) {
            expectReplay(from, to, kSceneNoBoost);
        }
    }
}

/// Whatever inputs are open before and after, the room in force is always
/// enough, also under a strong boost.
// uses-cert: stamp GOLD E28E-EB0E-B82B-436C
TEST(SceneReplay, TheRoomIsNeverShort)
{
    for (const MixScene& from : everyOpenSet()) {
        for (const MixScene& to : everyOpenSet()) {
            expectReplay(from, to, kSceneNoBoost);
            expectReplay(from, to, kSceneStrongBoost);
        }
    }
}

/// Powering the optical output on brings the program to the target scene.
// uses-cert: stamp GOLD D03D-3C11-2443-8A78
TEST(SceneReplay, IntoAPoweredOpticalOutput)
{
    expectReplay(radioScene(), busyScene(), kSceneNoBoost);
}
