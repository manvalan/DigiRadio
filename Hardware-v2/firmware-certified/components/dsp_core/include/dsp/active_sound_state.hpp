// uses-cert: stamp-file GOLD 0F74-DD78-5228-1573
/// @file
/// What the listener left playing: the names of the scene and of the preset,
/// and whether the optical output is on. Pure values.
#pragma once

#include "dsp/eq_preset.hpp"
#include "dsp/mix_strips.hpp"
#include "dsp/scene_id.hpp"

namespace dsp {

/// The active sound state, kept across restarts.
// uses-cert: stamp GOLD 4547-C6AE-58C7-993B
struct ActiveSoundState {
    /// The scene playing.
    mixer::SceneId scene;
    /// The preset of the equalizer.
    PresetId preset;
    /// Power of the optical output.
    mixer::OutputPower optical;

    /// Same state.
    [[nodiscard]] bool operator==(const ActiveSoundState&) const = default;
};

/// The state of a radio that never saved one.
constexpr ActiveSoundState kFactoryActiveSound{
    mixer::FactoryScene::Radio, FactoryPreset::Neutral,
    mixer::OutputPower::Off};

}  // namespace dsp
