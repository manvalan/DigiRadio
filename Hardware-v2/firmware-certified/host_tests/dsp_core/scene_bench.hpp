// uses-cert: stamp-file GOLD B3F6-1994-A197-E0FF
/// @file
/// Scenes and steps shared by the tests of the v6 scenes.
#pragma once

#include <vector>

#include "dsp/factory_scenes.hpp"
#include "dsp/scene_transition.hpp"
#include "scene_test_constants.hpp"

namespace dsp::test {

using mixer::ChannelGain;
using mixer::FactoryScene;
using mixer::InputStrip;
using mixer::MixScene;
using mixer::OutputStrip;
using Steps = std::vector<mixer::scene::SceneStep>;

/// The gain of that level.
// uses-cert: stamp GOLD 08E4-652F-1EE4-3BF2
inline ChannelGain gainOf(core::Level<core::ddB> level)
{
    return ChannelGain::make(level).value();
}

/// The room of that level.
// uses-cert: stamp GOLD 2295-30CD-6DDA-0958
inline mixer::Headroom roomOf(core::Level<core::ddB> level)
{
    return mixer::Headroom::make(level).value();
}

/// The boost of that level.
// uses-cert: stamp GOLD A166-A9C4-3A37-55FF
inline mixer::EqBoost boostOf(core::Level<core::ddB> level)
{
    return mixer::EqBoost::make(level).value();
}

/// The factory scene of the radio.
// uses-cert: stamp GOLD 04F7-506C-FE27-C6DB
inline MixScene radioScene()
{
    return mixer::factoryScene(FactoryScene::Radio);
}

/// The steps between the scenes with a flat curve.
// uses-cert: stamp GOLD 67CA-5A5C-088F-8CB1
inline Steps flatSteps(const MixScene& from, const MixScene& to)
{
    return mixer::scene::transition(from, to, boostOf(kSceneNoBoost));
}

}  // namespace dsp::test
