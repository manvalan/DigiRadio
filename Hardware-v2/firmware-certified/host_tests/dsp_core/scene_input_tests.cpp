// uses-cert: stamp-file GOLD BA7A-FD10-F4F0-6532
/// @file
/// Host tests of the headroom and input steps of a change of scene.

#include <gtest/gtest.h>

#include "scene_bench.hpp"

namespace {

using dsp::MixerInput;
using dsp::MuteState;
using dsp::mixer::scene::WriteHeadroom;
using dsp::mixer::scene::WriteInputLevel;
using dsp::mixer::scene::WriteInputMute;
using namespace dsp::test;

/// The radio scene with the radio input set so.
// uses-cert: stamp GOLD AF87-8EC0-CA3A-23A1
MixScene radioAt(core::Level<core::ddB> level, MuteState mute)
{
    return radioScene().withInput(MixerInput::Radio, {gainOf(level), mute});
}

}  // namespace

/// An identical scene gives no step, whatever the boost.
// uses-cert: stamp GOLD CD37-6395-1833-745C
TEST(SceneInputs, SameSceneGivesNoStep)
{
    EXPECT_EQ(flatSteps(radioScene(), radioScene()), Steps{});
    EXPECT_EQ(dsp::mixer::scene::transition(radioScene(), radioScene(),
                                            boostOf(kSceneStrongBoost)),
              Steps{});
}

/// A second input gets its room before it opens.
// uses-cert: stamp GOLD 06FC-4FFF-DDE5-54DB
TEST(SceneInputs, RoomIsMadeBeforeTheSecondInputOpens)
{
    const MixScene both =
        dsp::mixer::factoryScene(FactoryScene::RadioPlusPhone);
    EXPECT_EQ(flatSteps(radioScene(), both),
              (Steps{WriteHeadroom{roomOf(kSceneOneInputRoom)},
                     WriteInputLevel{MixerInput::Bluetooth,
                                     gainOf(kSceneUnity)}}));
}

/// The room is given back after the second input closed.
// uses-cert: stamp GOLD 1C49-FF20-5A32-F416
TEST(SceneInputs, RoomIsGivenBackLast)
{
    const MixScene both =
        dsp::mixer::factoryScene(FactoryScene::RadioPlusPhone);
    EXPECT_EQ(flatSteps(both, radioScene()),
              (Steps{WriteInputLevel{MixerInput::Bluetooth,
                                     dsp::mixer::kClosedChannel},
                     WriteHeadroom{roomOf(kSceneNoRoom)}}));
}

/// The boost of the curve takes its share of the room.
// uses-cert: stamp GOLD 33D5-00E2-BCE9-2F0E
TEST(SceneInputs, AStrongBoostChangesTheRoom)
{
    const MixScene both =
        dsp::mixer::factoryScene(FactoryScene::RadioPlusPhone);
    const auto steps = dsp::mixer::scene::transition(
        radioScene(), both, boostOf(kSceneStrongBoost));
    ASSERT_FALSE(steps.empty());
    EXPECT_EQ(steps.front(), dsp::mixer::scene::SceneStep{
                                 WriteHeadroom{roomOf(kSceneBothRoom)}});
}

/// The input that closes is written before the one that opens, also when it
/// comes later in the order of the inputs.
// uses-cert: stamp GOLD B31D-1F9E-CB75-6451
TEST(SceneInputs, ClosingComesBeforeOpening)
{
    const MixScene phone =
        dsp::mixer::factoryScene(FactoryScene::Bluetooth);
    EXPECT_EQ(flatSteps(phone, radioScene()),
              (Steps{WriteInputLevel{MixerInput::Bluetooth,
                                     dsp::mixer::kClosedChannel},
                     WriteInputLevel{MixerInput::Radio,
                                     gainOf(kSceneUnity)}}));
}

/// A closing mute is written before the level of its input.
// uses-cert: stamp GOLD 484C-CEB7-4F63-1AFE
TEST(SceneInputs, MutingComesBeforeTheLevel)
{
    EXPECT_EQ(flatSteps(radioScene(), radioAt(kSceneLoud, MuteState::Muted)),
              (Steps{WriteInputMute{MixerInput::Radio, MuteState::Muted},
                     WriteInputLevel{MixerInput::Radio,
                                     gainOf(kSceneLoud)}}));
}

/// An opening mute is written after the level of its input.
// uses-cert: stamp GOLD 1D52-25A6-125B-4CC8
TEST(SceneInputs, UnmutingComesAfterTheLevel)
{
    EXPECT_EQ(flatSteps(radioAt(kSceneUnity, MuteState::Muted),
                        radioAt(kSceneSoft, MuteState::Passing)),
              (Steps{WriteInputLevel{MixerInput::Radio, gainOf(kSceneSoft)},
                     WriteInputMute{MixerInput::Radio, MuteState::Passing}}));
}

/// An input that rises waits for one that falls.
// uses-cert: stamp GOLD 0D2F-36F1-B332-212C
TEST(SceneInputs, FallingComesBeforeRising)
{
    const MixScene from = radioAt(kSceneSoft, MuteState::Passing)
                              .withInput(MixerInput::Esp32,
                                         {gainOf(kSceneUnity),
                                          MuteState::Passing});
    const MixScene to = radioAt(kSceneUnity, MuteState::Passing)
                            .withInput(MixerInput::Esp32,
                                       {gainOf(kSceneSofter),
                                        MuteState::Passing});
    EXPECT_EQ(flatSteps(from, to),
              (Steps{WriteInputLevel{MixerInput::Esp32,
                                     gainOf(kSceneSofter)},
                     WriteInputLevel{MixerInput::Radio,
                                     gainOf(kSceneUnity)}}));
}
