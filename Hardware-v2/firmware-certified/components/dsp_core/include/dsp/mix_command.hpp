// uses-cert: stamp-file GOLD E8B5-3003-BBA2-EE57
/// @file
/// The commands of the DSP task on the v6 mixer, equalizer and outputs.
#pragma once

#include <optional>
#include <variant>
#include <vector>

#include "dsp/eq_curve.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/scene_change.hpp"
#include "dsp/scene_id.hpp"
#include "dsp/speaker_correction.hpp"

namespace dsp::mixer {

/// Change strips of the scene that plays; all of them or none.
// uses-cert: stamp GOLD AA2F-E0AA-F9CB-FF79
struct EditScene {
    /// What to change, in order.
    std::vector<scene::SceneChange> changes;
};

/// Apply a scene, already read from where it is kept.
// uses-cert: stamp GOLD 3F4C-0626-3353-E260
struct RecallScene {
    /// Its name.
    SceneId id;
    /// Its strips.
    MixScene scene;
};

/// Play a curve on the equalizer.
// uses-cert: stamp GOLD 9040-EB7E-57F2-0988
struct ShapeEq {
    /// The curve.
    EqCurve curve;
    /// The preset it comes from; none for a curve of its own.
    std::optional<PresetId> preset;
};

/// Put the correction of one output in its stages.
// uses-cert: stamp GOLD 836F-5442-C572-AE68
struct LoadCorrection {
    /// The words of the stages.
    SpeakerCorrection words;
};

/// One command on the mixer, the equalizer or an output.
using MixCommand =
    std::variant<EditScene, RecallScene, ShapeEq, LoadCorrection>;

}  // namespace dsp::mixer
