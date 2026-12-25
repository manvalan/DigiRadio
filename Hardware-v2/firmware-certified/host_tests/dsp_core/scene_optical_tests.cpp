// uses-cert: stamp-file GOLD C75E-1E77-5086-C25E
/// @file
/// Host tests of the steps that power the optical output.

#include <gtest/gtest.h>

#include "scene_bench.hpp"

namespace {

using dsp::MixerOutput;
using dsp::MuteState;
using dsp::mixer::OutputPower;
using dsp::mixer::StereoRouting;
using dsp::mixer::scene::SwitchOutputPower;
using dsp::mixer::scene::WriteOutputLevel;
using dsp::mixer::scene::WriteOutputMute;
using dsp::mixer::scene::WriteOutputRouting;
using namespace dsp::test;

/// The radio scene with that optical strip.
// uses-cert: stamp GOLD 45CB-A742-B097-87F5
MixScene optical(const OutputStrip& wanted)
{
    return radioScene().withOutput(MixerOutput::Toslink, wanted).value();
}

/// The optical strip with those values.
// uses-cert: stamp GOLD 2585-DC7E-3E38-715C
OutputStrip strip(OutputPower power, core::Level<core::ddB> level,
                  MuteState mute, StereoRouting routing)
{
    return {gainOf(level), mute, routing, power};
}

/// The step that writes the optical mute.
// uses-cert: stamp GOLD 2EFA-0EDA-818A-6F3A
WriteOutputMute opticalMute(MuteState mute)
{
    return {MixerOutput::Toslink, mute};
}

/// The step that switches the optical power.
// uses-cert: stamp GOLD EF0E-2437-B463-068C
SwitchOutputPower opticalPower(OutputPower power)
{
    return {MixerOutput::Toslink, power};
}

/// The step that writes the optical level.
// uses-cert: stamp GOLD 3C88-D7FE-A7F6-0FB3
WriteOutputLevel opticalLevel(core::Level<core::ddB> level)
{
    return {MixerOutput::Toslink, gainOf(level)};
}

/// The step that writes the optical routing.
// uses-cert: stamp GOLD AB4C-1758-20DB-9123
WriteOutputRouting opticalRouting(StereoRouting routing)
{
    return {MixerOutput::Toslink, dsp::mixer::crossOf(routing)};
}

const OutputStrip kOff = strip(OutputPower::Off, kSceneUnity,
                               MuteState::Passing, StereoRouting::Stereo);
const OutputStrip kOn = strip(OutputPower::On, kSceneUnity,
                              MuteState::Passing, StereoRouting::Stereo);
const OutputStrip kChangedOff = strip(
    OutputPower::Off, kSceneSoft, MuteState::Muted, StereoRouting::Mono);
const OutputStrip kChangedOn = strip(
    OutputPower::On, kSceneSoft, MuteState::Muted, StereoRouting::Mono);

}  // namespace

/// Power on first, then every value of the strip, the mute last.
// uses-cert: stamp GOLD 9961-8A15-275E-6724
TEST(SceneOptical, PowerOnWritesTheWholeStrip)
{
    EXPECT_EQ(flatSteps(optical(kOff), optical(kOn)),
              (Steps{opticalPower(OutputPower::On),
                     opticalLevel(kSceneUnity),
                     opticalRouting(StereoRouting::Stereo),
                     opticalMute(MuteState::Passing)}));
}

/// Muted first, then off; the mute of the scene is not what is written.
// uses-cert: stamp GOLD 616C-8B2A-7220-7F28
TEST(SceneOptical, PowerOffMutesFirst)
{
    EXPECT_EQ(flatSteps(optical(kOn), optical(kOff)),
              (Steps{opticalMute(MuteState::Muted),
                     opticalPower(OutputPower::Off)}));
}

/// Values that move while the output goes off are not written.
// uses-cert: stamp GOLD FFC4-0F6A-478C-DE51
TEST(SceneOptical, PowerOffWritesNoOtherValue)
{
    EXPECT_EQ(flatSteps(optical(kOn), optical(kChangedOff)),
              (Steps{opticalMute(MuteState::Muted),
                     opticalPower(OutputPower::Off)}));
}

/// Nothing is written to an output that stays off.
// uses-cert: stamp GOLD 9263-C32F-82F6-A508
TEST(SceneOptical, AnOffOutputIsOnlyRemembered)
{
    EXPECT_EQ(flatSteps(optical(kOff), optical(kChangedOff)), Steps{});
}

/// What changed while off reaches the program at the next power on.
// uses-cert: stamp GOLD B148-DD85-1B16-67E5
TEST(SceneOptical, RememberedValuesArriveAtPowerOn)
{
    EXPECT_EQ(flatSteps(optical(kChangedOff), optical(kChangedOn)),
              (Steps{opticalPower(OutputPower::On),
                     opticalLevel(kSceneSoft),
                     opticalRouting(StereoRouting::Mono),
                     opticalMute(MuteState::Muted)}));
}
