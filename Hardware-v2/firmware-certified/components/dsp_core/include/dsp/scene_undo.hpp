// uses-cert: stamp-file GOLD 31AE-097A-4938-63AF
/// @file
/// How the program goes back to a scene after a change of scene failed part
/// way. Pure: nothing is written.
#pragma once

#include <span>
#include <vector>

#include "dsp/headroom_rule.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_step.hpp"

namespace dsp::mixer::scene {

/// The way back.
// uses-cert: stamp GOLD 3E28-0F09-5030-FB7A
struct SceneUndo {
    /// The scene its gains step from: for each strip the softer of the gain
    /// left and the one being written, so that no step is louder than the
    /// scene gone back to.
    MixScene from;
    /// The steps, the first of them the careful headroom when one moved.
    std::vector<SceneStep> steps;
};

/// What brings `previous` back after the steps `attempted` were written or
/// tried. Every value they touched is written again as `previous` holds it;
/// an output that `previous` had off is muted and switched off.
[[nodiscard]] SceneUndo undoOf(const MixScene& previous,
    std::span<const SceneStep> attempted, EqBoost boost);

}  // namespace dsp::mixer::scene
