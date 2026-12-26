// uses-cert: stamp-file GOLD 954F-B79B-6F68-FF22
/// @file
/// Host tests of the output steps of a change of scene.

#include <gtest/gtest.h>

#include "scene_bench.hpp"

namespace {

using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputPower;
using dsp::mixer::StereoRouting;
using dsp::mixer::scene::WriteOutputLevel;
using dsp::mixer::scene::WriteOutputMute;
using dsp::mixer::scene::WriteOutputRouting;
using namespace dsp::test;

/// The speaker strip with those values.
// uses-cert: stamp GOLD 0E03-1D1B-EFBD-4704
OutputStrip strip(core::Level<core::ddB> level, MuteState mute,
                  StereoRouting routing)
{
    return {gainOf(level), mute, routing, OutputPower::On};
}

/// The radio scene with that speaker strip.
// uses-cert: stamp GOLD B6D9-A934-2F31-B886
MixScene speaker(const OutputStrip& wanted)
{
    return radioScene().withOutput(MixerOutput::BtSpeaker, wanted).value();
}

/// The step that writes the speaker mute.
// uses-cert: stamp GOLD DAEB-4F3B-A95A-8638
WriteOutputMute speakerMute(MuteState mute)
{
    return {MixerOutput::BtSpeaker, mute};
}

/// The step that writes the speaker routing.
// uses-cert: stamp GOLD 514C-9571-289C-2D7C
WriteOutputRouting speakerRouting(StereoRouting routing)
{
    return {MixerOutput::BtSpeaker, dsp::mixer::crossOf(routing)};
}

/// The step that writes the speaker level.
// uses-cert: stamp GOLD 20E1-3A72-DB59-5EF0
WriteOutputLevel speakerLevel(core::Level<core::ddB> level)
{
    return {MixerOutput::BtSpeaker, gainOf(level)};
}

const OutputStrip kPlain =
    strip(kSceneUnity, MuteState::Passing, StereoRouting::Stereo);
const OutputStrip kQuiet =
    strip(kSceneUnity, MuteState::Muted, StereoRouting::Stereo);

}  // namespace

/// Only the level of the output that moved is written.
// uses-cert: stamp GOLD E9C0-DBE0-C3EE-8980
TEST(SceneOutputs, ALevelAloneIsOneStep)
{
    const auto soft =
        strip(kSceneSoft, MuteState::Passing, StereoRouting::Stereo);
    EXPECT_EQ(flatSteps(speaker(kPlain), speaker(soft)),
              (Steps{speakerLevel(kSceneSoft)}));
}

/// A mute alone is one step.
// uses-cert: stamp GOLD F949-15DF-E718-63E1
TEST(SceneOutputs, AMuteAloneIsOneStep)
{
    EXPECT_EQ(flatSteps(speaker(kPlain), speaker(kQuiet)),
              (Steps{speakerMute(MuteState::Muted)}));
    EXPECT_EQ(flatSteps(speaker(kQuiet), speaker(kPlain)),
              (Steps{speakerMute(MuteState::Passing)}));
}

/// A heard output is rerouted under its own mute.
// uses-cert: stamp GOLD 49E5-DBA2-4A8F-B2BE
TEST(SceneOutputs, RoutingChangesUnderTheMute)
{
    const auto mono =
        strip(kSceneUnity, MuteState::Passing, StereoRouting::Mono);
    EXPECT_EQ(flatSteps(speaker(kPlain), speaker(mono)),
              (Steps{speakerMute(MuteState::Muted),
                     speakerRouting(StereoRouting::Mono),
                     speakerMute(MuteState::Passing)}));
}

/// A level that moves with the routing moves under the same mute.
// uses-cert: stamp GOLD 7CD8-1BC8-A236-EC54
TEST(SceneOutputs, LevelMovesUnderTheRoutingMute)
{
    const auto next =
        strip(kSceneSoft, MuteState::Passing, StereoRouting::Swapped);
    EXPECT_EQ(flatSteps(speaker(kPlain), speaker(next)),
              (Steps{speakerMute(MuteState::Muted),
                     speakerLevel(kSceneSoft),
                     speakerRouting(StereoRouting::Swapped),
                     speakerMute(MuteState::Passing)}));
}

/// A muted output is only rerouted.
// uses-cert: stamp GOLD C713-0231-4BE0-2F1F
TEST(SceneOutputs, AMutedOutputIsOnlyRerouted)
{
    const auto next =
        strip(kSceneUnity, MuteState::Muted, StereoRouting::LeftOnly);
    EXPECT_EQ(flatSteps(speaker(kQuiet), speaker(next)),
              (Steps{speakerRouting(StereoRouting::LeftOnly)}));
}

/// An output that ends muted is muted before anything else moves.
// uses-cert: stamp GOLD E3B4-943A-3887-80BB
TEST(SceneOutputs, MutingComesFirst)
{
    const auto next =
        strip(kSceneLoud, MuteState::Muted, StereoRouting::RightOnly);
    EXPECT_EQ(flatSteps(speaker(kPlain), speaker(next)),
              (Steps{speakerMute(MuteState::Muted),
                     speakerLevel(kSceneLoud),
                     speakerRouting(StereoRouting::RightOnly)}));
}

/// An output that opens is opened after its level.
// uses-cert: stamp GOLD 030F-2029-9B9B-1A8A
TEST(SceneOutputs, UnmutingComesLast)
{
    const auto next =
        strip(kSceneSoft, MuteState::Passing, StereoRouting::Stereo);
    EXPECT_EQ(flatSteps(speaker(kQuiet), speaker(next)),
              (Steps{speakerLevel(kSceneSoft),
                     speakerMute(MuteState::Passing)}));
}

/// Rerouting an output that opens mutes it again before routing it.
// uses-cert: stamp GOLD 53DB-BA83-8366-041F
TEST(SceneOutputs, OpeningWithANewRoutingStillMutesFirst)
{
    const auto next =
        strip(kSceneUnity, MuteState::Passing, StereoRouting::Mono);
    EXPECT_EQ(flatSteps(speaker(kQuiet), speaker(next)),
              (Steps{speakerMute(MuteState::Muted),
                     speakerRouting(StereoRouting::Mono),
                     speakerMute(MuteState::Passing)}));
}

/// The other outputs are written by their own names, after the inputs.
// uses-cert: stamp GOLD 304A-847C-EB14-7E92
TEST(SceneOutputs, OutputsFollowTheInputs)
{
    const MixScene from = radioScene();
    const MixScene to =
        dsp::mixer::factoryScene(FactoryScene::Bluetooth)
            .withOutput(MixerOutput::Esp32, kQuiet)
            .value();
    const auto steps = flatSteps(from, to);
    ASSERT_FALSE(steps.empty());
    EXPECT_EQ(steps.back(),
              (dsp::mixer::scene::SceneStep{WriteOutputMute{
                  MixerOutput::Esp32, MuteState::Muted}}));
}
