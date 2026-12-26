// uses-cert: stamp-file GOLD BF2C-43F7-831D-4967
/// @file
/// Host tests of the changes one request asks of a v6 scene.

#include <gtest/gtest.h>

#include <initializer_list>

#include "core/unit_ranges.hpp"
#include "dsp/factory_scenes.hpp"
#include "dsp/scene_rules.hpp"
#include "fake_inputs.hpp"
#include "scene_bench.hpp"

namespace {

using dsp::MixerInput;
using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputPower;
using dsp::mixer::StereoRouting;
using dsp::mixer::scene::InputNotSelectable;
using dsp::mixer::scene::OutputAlwaysOn;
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
// uses-cert: stamp GOLD 80BC-4F4D-DE4C-65C2
std::expected<SceneOutcome, SceneRefusal> apply(
    std::initializer_list<SceneChange> changes)
{
    return SceneRules::apply(radioScene(), std::vector(changes),
                             boostOf(kSceneNoBoost), FakeInputs{});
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
const SceneChange kSpeakerOff =
    SetOutputPower{MixerOutput::BtSpeaker, OutputPower::Off};

/// Inputs where the Bluetooth one may not open.
// uses-cert: stamp GOLD C34E-DBB7-DB27-E88E
FakeInputs noBluetooth()
{
    FakeInputs inputs;
    inputs.forbidden = MixerInput::Bluetooth;
    return inputs;
}

/// The changes on that scene while Bluetooth may not open.
// uses-cert: stamp GOLD 75C8-7AE6-F312-61E7
std::expected<SceneOutcome, SceneRefusal> forbidding(
    const MixScene& scene, std::initializer_list<SceneChange> changes)
{
    return SceneRules::apply(scene, std::vector(changes),
                             boostOf(kSceneNoBoost), noBluetooth());
}

const SceneRefusal kNoBluetooth =
    InputNotSelectable{MixerInput::Bluetooth};
const SceneChange kOpenBluetooth =
    SetInputLevel{MixerInput::Bluetooth, gainOf(kSceneUnity)};
const SceneChange kSoftBluetooth =
    SetInputLevel{MixerInput::Bluetooth, gainOf(kSceneSoft)};
const SceneChange kMuteBluetooth =
    SetInputMute{MixerInput::Bluetooth, MuteState::Muted};
const SceneChange kShutBluetooth =
    SetInputLevel{MixerInput::Bluetooth, dsp::mixer::kClosedChannel};

/// The radio scene with the Bluetooth input already heard, softly.
// uses-cert: stamp GOLD 154F-8860-51A3-641F
MixScene bluetoothHeard()
{
    return radioScene().withInput(MixerInput::Bluetooth,
                                  {gainOf(kSceneSoft), MuteState::Passing});
}

}  // namespace

// uses-cert: stamp GOLD F955-6C26-26B2-A5C1
TEST(SceneRulesInputs, AnEditThatOpensAForbiddenInputIsRefusedWhole)
{
    const auto outcome =
        forbidding(radioScene(), {kSoftRadio, kOpenBluetooth});
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), kNoBluetooth);
}

// uses-cert: stamp GOLD 0A80-70E0-73CE-1564
TEST(SceneRulesInputs, AForbiddenInputHeardMayNotBeRaised)
{
    const auto outcome = forbidding(bluetoothHeard(), {kOpenBluetooth});
    ASSERT_FALSE(outcome.has_value());
    EXPECT_EQ(outcome.error(), kNoBluetooth);
}

// uses-cert: stamp GOLD AA0E-36AF-061B-3FBE
TEST(SceneRulesInputs, AForbiddenInputMayBeClosedMutedOrLowered)
{
    EXPECT_TRUE(forbidding(bluetoothHeard(), {kShutBluetooth}));
    EXPECT_TRUE(forbidding(bluetoothHeard(), {kMuteBluetooth}));
    const MixScene loud = radioScene().withInput(MixerInput::Bluetooth,
        {gainOf(kSceneUnity), MuteState::Passing});
    EXPECT_TRUE(forbidding(loud, {kSoftBluetooth}));
}

/// A level set under the mute is not heard: the unmute is what opens.
// uses-cert: stamp GOLD DC54-C50E-FEB7-9CBF
TEST(SceneRulesInputs, AForbiddenInputSetUnderItsMuteStaysShut)
{
    EXPECT_TRUE(forbidding(radioScene(), {kMuteBluetooth, kOpenBluetooth}));
}

// uses-cert: stamp GOLD BAF1-3A34-F30D-2148
TEST(SceneRulesInputs, OtherInputsOpenWhileOneIsForbidden)
{
    EXPECT_TRUE(forbidding(radioScene(),
        {SetInputLevel{MixerInput::Esp32, gainOf(kSceneUnity)}}));
}

// uses-cert: stamp GOLD D80C-0EF8-6470-3435
TEST(SceneRulesInputs, AWholeSceneIsHeldToTheSameRule)
{
    const auto phone = dsp::mixer::factoryScene(
        dsp::mixer::FactoryScene::Bluetooth);
    const auto refused =
        SceneRules::admits(radioScene(), phone, noBluetooth());
    ASSERT_FALSE(refused.has_value());
    EXPECT_EQ(refused.error(), kNoBluetooth);
    EXPECT_TRUE(SceneRules::admits(radioScene(), phone, FakeInputs{}));
}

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
// uses-cert: stamp GOLD 2A62-451A-06F4-71FF
TEST(SceneRulesApply, UsesTheBoost)
{
    const std::vector<SceneChange> changes{
        SetInputLevel{MixerInput::Bluetooth, gainOf(kSceneUnity)}};
    const auto outcome = SceneRules::apply(radioScene(), changes,
                                           boostOf(kSceneStrongBoost),
                                           FakeInputs{});
    ASSERT_TRUE(outcome.has_value());
    EXPECT_EQ(outcome->steps,
              dsp::mixer::scene::transition(radioScene(), outcome->scene,
                                            boostOf(kSceneStrongBoost)));
}

/// Only the optical output can be switched off.
// uses-cert: stamp GOLD 7F31-89B8-0043-A162
TEST(SceneRulesApply, TheOtherOutputsStayOn)
{
    expectRefused({kSpeakerOff}, OutputAlwaysOn{});
    expectRefused({SetOutputPower{MixerOutput::Esp32, OutputPower::Off}},
                  OutputAlwaysOn{});
}

/// The speaker takes every level of the volume range: it has no ceiling of
/// its own.
// uses-cert: stamp GOLD F4E6-7599-AF04-81E1
TEST(SceneRulesApply, TheSpeakerHasTheWholeVolumeRange)
{
    for (const auto level :
         {core::VolumeRange::kMin, core::VolumeRange::kMax}) {
        EXPECT_TRUE(apply({SetOutputLevel{MixerOutput::BtSpeaker,
                                          gainOf(level)}})
                        .has_value());
    }
}

/// The speaker may be closed.
// uses-cert: stamp GOLD 0E1C-F058-41BF-2099
TEST(SceneRulesApply, TheSpeakerMayBeClosed)
{
    EXPECT_TRUE(apply({SetOutputLevel{MixerOutput::BtSpeaker,
                                      dsp::mixer::kClosedChannel}})
                    .has_value());
}

/// One change that cannot be made refuses the whole request.
// uses-cert: stamp GOLD 25EB-48CD-6B2A-C160
TEST(SceneRulesApply, AllOrNothing)
{
    expectRefused({kSoftRadio, kSpeakerOff},
                  OutputAlwaysOn{});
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
