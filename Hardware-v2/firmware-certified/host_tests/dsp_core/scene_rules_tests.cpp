// uses-cert: stamp-file GOLD F4AD-CF4B-76DC-8BED
/// @file
/// Host tests of the changes one request asks of a v6 scene.

#include <gtest/gtest.h>

#include <initializer_list>

#include "dsp/scene_rules.hpp"
#include "scene_bench.hpp"

namespace {

using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputPower;
using dsp::mixer::StereoRouting;
using dsp::mixer::scene::SceneChange;
using dsp::mixer::scene::SceneOutcome;
using dsp::mixer::scene::SceneRefusal;
using dsp::mixer::scene::SceneRules;
using dsp::mixer::scene::SetInputLevel;
using dsp::mixer::scene::SetInputMute;
using dsp::mixer::scene::SetOutputLevel;
using dsp::mixer::scene::SetOutputMute;
using dsp::mixer::scene::SetOutputPower;
using dsp::mixer::scene::SetOutputRouting;
using namespace dsp::test;

/// The changes applied to the radio scene with a flat curve.
// uses-cert: stamp GOLD 1432-A7F4-0D9E-3084
std::expected<SceneOutcome, SceneRefusal> apply(
    std::initializer_list<SceneChange> changes)
{
    return SceneRules::apply(radioScene(), std::vector(changes),
                             boostOf(kSceneNoBoost));
}

/// Expects the changes to give that scene and the steps towards it.
// uses-cert: stamp GOLD 6B49-6E97-8377-CBDA
void expectScene(std::initializer_list<SceneChange> changes,
                 const MixScene& want)
{
    const auto outcome = apply(changes);
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(outcome->scene, want);
    EXPECT_EQ(outcome->steps, flatSteps(radioScene(), want));
}

/// Expects the changes to be refused so.
// uses-cert: stamp GOLD BC74-0466-388B-2A74
void expectRefused(std::initializer_list<SceneChange> changes,
                   SceneRefusal want)
{
    const auto outcome = apply(changes);
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), want);
}

/// The radio scene with that output strip.
// uses-cert: stamp GOLD 0814-48DC-B279-DAE6
MixScene withOutput(MixerOutput output, const OutputStrip& strip)
{
    return radioScene().withOutput(output, strip).value();
}

const SceneChange kSoftRadio =
    SetInputLevel{MixerInput::Radio, gainOf(kSceneSoft)};
const SceneChange kLoudSpeaker =
    SetOutputLevel{MixerOutput::BtSpeaker, gainOf(kSceneLoud)};
const SceneChange kSpeakerOff =
    SetOutputPower{MixerOutput::BtSpeaker, OutputPower::Off};

}  // namespace

/// An empty request leaves the scene and asks nothing of the program.
// uses-cert: stamp GOLD 0B92-AE60-7D90-C447
TEST(SceneRulesApply, AnEmptyRequestChangesNothing)
{
    const auto outcome = apply({});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(outcome->scene, radioScene());
    EXPECT_EQ(outcome->steps, Steps{});
}

/// The two changes of an input reach its strip.
// uses-cert: stamp GOLD 8C8B-F96A-8E1B-1A04
TEST(SceneRulesApply, ChangesAnInput)
{
    expectScene({kSoftRadio,
                 SetInputMute{MixerInput::Radio, MuteState::Muted}},
                radioScene().withInput(
                    MixerInput::Radio,
                    {gainOf(kSceneSoft), MuteState::Muted}));
}

/// The four changes of an output reach its strip.
// uses-cert: stamp GOLD 4EC6-DDFC-72E2-B904
TEST(SceneRulesApply, ChangesAnOutput)
{
    expectScene(
        {SetOutputLevel{MixerOutput::Toslink, gainOf(kSceneSoft)},
         SetOutputMute{MixerOutput::Toslink, MuteState::Muted},
         SetOutputRouting{MixerOutput::Toslink, StereoRouting::Mono},
         SetOutputPower{MixerOutput::Toslink, OutputPower::On}},
        withOutput(MixerOutput::Toslink,
                   {gainOf(kSceneSoft), MuteState::Muted,
                    StereoRouting::Mono, OutputPower::On}));
}

/// The steps follow the boost of the active curve.
// uses-cert: stamp GOLD D203-E3B2-D7AB-0D9C
TEST(SceneRulesApply, UsesTheBoost)
{
    const std::vector<SceneChange> changes{
        SetInputLevel{MixerInput::Bluetooth, gainOf(kSceneUnity)}};
    const auto outcome = SceneRules::apply(radioScene(), changes,
                                           boostOf(kSceneStrongBoost));
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(outcome->steps,
              dsp::mixer::scene::transition(radioScene(), outcome->scene,
                                            boostOf(kSceneStrongBoost)));
}

/// Only the optical output can be switched off.
// uses-cert: stamp GOLD BF86-E56B-73DF-C3DE
TEST(SceneRulesApply, TheOtherOutputsStayOn)
{
    expectRefused({kSpeakerOff}, SceneRefusal::OutputAlwaysOn);
    expectRefused({SetOutputPower{MixerOutput::Esp32, OutputPower::Off}},
                  SceneRefusal::OutputAlwaysOn);
}

/// The speaker stops at its ceiling; the other outputs go further.
// uses-cert: stamp GOLD 8601-7EA9-F537-AC8C
TEST(SceneRulesApply, TheSpeakerHasACeiling)
{
    expectRefused({kLoudSpeaker}, SceneRefusal::AboveSpeakerCeiling);
    EXPECT_TRUE(apply({SetOutputLevel{MixerOutput::BtSpeaker,
                                      gainOf(kSceneUnity)}})
                    .has_value());
    EXPECT_TRUE(apply({SetOutputLevel{MixerOutput::Esp32,
                                      gainOf(kSceneLoud)}})
                    .has_value());
}

/// The speaker may be closed.
// uses-cert: stamp GOLD 0E1C-F058-41BF-2099
TEST(SceneRulesApply, TheSpeakerMayBeClosed)
{
    EXPECT_TRUE(apply({SetOutputLevel{MixerOutput::BtSpeaker,
                                      dsp::mixer::kClosedChannel}})
                    .has_value());
}

/// One change that cannot be made refuses the request, with the first
/// refusal.
// uses-cert: stamp GOLD A7A9-A684-68F5-90EB
TEST(SceneRulesApply, AllOrNothing)
{
    expectRefused({kSoftRadio, kSpeakerOff, kLoudSpeaker},
                  SceneRefusal::OutputAlwaysOn);
    expectRefused({kLoudSpeaker, kSpeakerOff},
                  SceneRefusal::AboveSpeakerCeiling);
}

/// A later change of the same value wins, and only the net change is done.
// uses-cert: stamp GOLD BAE5-34F1-0884-43B1
TEST(SceneRulesApply, TheLastChangeWins)
{
    const auto outcome = apply(
        {kSoftRadio,
         SetInputLevel{MixerInput::Radio, gainOf(kSceneSofter)}});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(outcome->steps,
              (Steps{dsp::mixer::scene::WriteInputLevel{
                  MixerInput::Radio, gainOf(kSceneSofter)}}));
    expectScene({kSoftRadio,
                 SetInputLevel{MixerInput::Radio, gainOf(kSceneUnity)}},
                radioScene());
}
