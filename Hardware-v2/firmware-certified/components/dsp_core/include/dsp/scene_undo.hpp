// uses-cert: stamp-file GOLD 76A6-7E37-C5F9-2558
/// @file
/// How the program goes back to a scene after a change of scene failed part
/// way. Pure: nothing is written.
#pragma once

#include <optional>
#include <span>
#include <vector>

#include "dsp/gain_glide.hpp"
#include "dsp/headroom_rule.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_step.hpp"

namespace dsp::mixer::scene {

/// The way back.
// uses-cert: stamp GOLD C249-ED5F-36E6-79C2
struct SceneUndo {
    /// The scene its gains step from: for each strip the gain it arrived at,
    /// or the one reached in the glide that failed.
    MixScene from;
    /// The level step that writes the reached gain once more, played before
    /// all others: the failed write may have arrived, and after this one the
    /// gain is known again. None when no glide told how far it came.
    std::optional<SceneStep> again;
    /// The steps, the first of them the careful headroom when one moved.
    std::vector<SceneStep> steps;
};

/// What of a change of scene was carried out.
// uses-cert: stamp GOLD FB7F-1AAC-E1AE-B0CA
struct PartPlayed {
    /// The steps written or tried; the failed one, if tried, is the last.
    std::span<const SceneStep> attempted;
    /// How far the gain of the failed step came, when it tells.
    std::optional<ReachedGain> reached;
};

/// What brings `previous` back after that part of a change. Every value its
/// steps touched is written again as `previous` holds it; an output that
/// `previous` had off is muted and switched off.
[[nodiscard]] SceneUndo undoOf(
    const MixScene& previous, const PartPlayed& played, EqBoost boost);

/// Notes that a step of the way back was written: the gain of a level step
/// is where that strip now stands. Other steps change nothing.
void noteWritten(SceneUndo& back, const SceneStep& written);

/// Notes that the glide of a level step failed after that gain: the strip
/// stands there, and the gain is written once more before anything else.
void startFromReached(
    SceneUndo& back, const SceneStep& failed, ReachedGain reached);

}  // namespace dsp::mixer::scene
