// uses-cert: stamp-file GOLD 3BF0-FAE9-4451-4AFA
/// @file
/// What the listener left playing: the scene, by name or as moved since,
/// the curve of the equalizer in the same two ways, and whether the optical
/// output is on. Pure values.
#pragma once

#include <variant>

#include "dsp/custom_scene.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/scene_id.hpp"

namespace dsp {

/// The scene playing: a named one not moved since it was applied, or the
/// strips moved without saving them.
using ActiveScene = std::variant<mixer::SceneId, CustomScene>;

/// The curve playing: a preset not moved since it was recalled, or a curve
/// shaped without saving it.
using ActiveCurve = std::variant<PresetId, EqCurve>;

/// The active sound state, kept across restarts.
// uses-cert: stamp GOLD 6341-3AF6-43B2-7437
struct ActiveSoundState {
    /// The scene.
    ActiveScene scene;
    /// The curve of the equalizer.
    ActiveCurve curve;
    /// Power of the optical output. It is the only owner of that power:
    /// the one a scene holds is not applied.
    mixer::OutputPower optical;

    /// Same state.
    [[nodiscard]] bool operator==(const ActiveSoundState&) const = default;
};

/// The state of a radio that never saved one.
constexpr ActiveSoundState kFactoryActiveSound{
    mixer::FactoryScene::Radio, FactoryPreset::Neutral,
    mixer::OutputPower::Off};

}  // namespace dsp
