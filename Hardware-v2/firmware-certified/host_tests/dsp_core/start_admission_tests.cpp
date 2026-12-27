// uses-cert: stamp-file GOLD A875-9265-AAE5-0990
/// @file
/// What the start does with each refusal of the rules of a scene.

#include <gtest/gtest.h>

#include <cstddef>

#include "dsp/factory_scenes.hpp"
#include "dsp/start_admission.hpp"

namespace {

namespace mixer = dsp::mixer;

/// The strips of the radio with the Bluetooth input open beside it.
// uses-cert: stamp GOLD 66A4-F837-EBB2-D89A
mixer::Admitted radioAndBluetooth()
{
    return {mixer::factoryScene(mixer::FactoryScene::Radio).withInput(
        dsp::MixerInput::Bluetooth,
        {mixer::kUnityChannel, dsp::MuteState::Passing})};
}

/// How many inputs of the scene are not closed.
// uses-cert: stamp GOLD 632E-9928-D23C-47F7
std::size_t openOf(const mixer::MixScene& scene)
{
    std::size_t open = 0;
    for (std::size_t at = 0; at < dsp::kMixerStripCount; ++at) {
        const auto input = static_cast<dsp::MixerInput>(at);
        open += mixer::isClosed(scene.input(input).level) ? 0 : 1;
    }
    return open;
}

}  // namespace

/// The input a refusal names is closed, the others are left.
// uses-cert: stamp GOLD 45F2-6F2E-F3E4-FE89
TEST(StartAdmission, ClosesTheInputTheRefusalNames)
{
    const auto next = mixer::afterRefusal(radioAndBluetooth(),
        mixer::scene::InputNotSelectable{dsp::MixerInput::Bluetooth});

    EXPECT_EQ(openOf(next.scene), 1U);
    EXPECT_EQ(next.withheld, dsp::StartHold{dsp::MixerInput::Bluetooth});
    EXPECT_EQ(next.hearing, mixer::Hearing::SavedSource);
}

/// A refusal that names no input leaves nothing open and ends the asking.
// uses-cert: stamp GOLD A924-C967-217D-B075
TEST(StartAdmission, ClosesEveryInputOnAnyOtherRefusal)
{
    const auto next = mixer::afterRefusal(
        radioAndBluetooth(), mixer::scene::OutputAlwaysOn{});

    EXPECT_EQ(openOf(next.scene), 0U);
    EXPECT_EQ(next.withheld, dsp::StartHold{dsp::SceneRefused{}});
    EXPECT_EQ(next.hearing, mixer::Hearing::Nothing);
}

/// The refusal of the whole scene is what is said, even after an input was
/// closed: that input is no longer why nothing plays.
// uses-cert: stamp GOLD C43B-B029-C4E0-C233
TEST(StartAdmission, SaysTheSceneRefusedAfterAnInputWasClosed)
{
    const auto closed = mixer::afterRefusal(radioAndBluetooth(),
        mixer::scene::InputNotSelectable{dsp::MixerInput::Bluetooth});

    const auto next =
        mixer::afterRefusal(closed, mixer::scene::OutputAlwaysOn{});

    EXPECT_EQ(openOf(next.scene), 0U);
    EXPECT_EQ(next.withheld, dsp::StartHold{dsp::SceneRefused{}});
}

/// Where nothing may be heard the saved source opens no input.
// uses-cert: stamp GOLD 4CC6-686F-14FE-C3CD
TEST(StartAdmission, OpensNoSourceAfterSuchARefusal)
{
    const auto through = radioAndBluetooth().scene;
    const auto refused = mixer::afterRefusal(
        radioAndBluetooth(), mixer::scene::OutputAlwaysOn{});

    EXPECT_EQ(mixer::startStrips(refused, through), refused.scene);
}

/// Else the strips start as the saved source is heard through them.
// uses-cert: stamp GOLD 9330-6C94-0A1A-A39F
TEST(StartAdmission, StartsAsTheSavedSourceIsHeard)
{
    const auto admitted = radioAndBluetooth();
    const auto through = mixer::inputsClosed(admitted.scene);

    EXPECT_EQ(mixer::startStrips(admitted, through), through);
}
