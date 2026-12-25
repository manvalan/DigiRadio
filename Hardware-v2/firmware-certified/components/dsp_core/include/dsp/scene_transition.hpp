// uses-cert: stamp-file GOLD C345-1375-B2F2-97B4
/// @file
/// The order in which the program is moved between two scenes. Pure:
/// nothing is written.
#pragma once

#include <vector>

#include "dsp/headroom_rule.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_step.hpp"

namespace dsp::mixer::scene {

/// The steps from `from` to `to` under the boost of the active curve. A
/// value that does not change gives no step.
[[nodiscard]] std::vector<SceneStep> transition(
    const MixScene& from, const MixScene& to, EqBoost boost);

}  // namespace dsp::mixer::scene
