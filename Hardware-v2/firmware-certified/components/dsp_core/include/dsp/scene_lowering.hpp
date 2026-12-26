// uses-cert: stamp-file GOLD 8A28-9B01-F5A8-4F27
/// @file
/// Whether changes of a scene only close or lower the sound. Pure.
#pragma once

#include <span>

#include "dsp/mix_scene.hpp"
#include "dsp/scene_change.hpp"

namespace dsp::mixer::scene {

/// True when every change mutes, switches a power off or takes a level
/// strictly below the one the strip has in `playing`; with no scene known
/// no level does. A routing never does.
[[nodiscard]] bool onlyLowers(
    std::span<const SceneChange> changes, const MixScene* playing);

}  // namespace dsp::mixer::scene
