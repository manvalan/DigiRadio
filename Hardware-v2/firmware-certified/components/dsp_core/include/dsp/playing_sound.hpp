// uses-cert: stamp-file GOLD BCD8-B00A-E16A-81E8
/// @file
/// The sound the program plays, as the DSP task publishes it.
#pragma once

#include <optional>

#include "dsp/active_sound_state.hpp"
#include "dsp/eq_curve.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/scene_id.hpp"
#include "dsp/start_hold.hpp"

namespace dsp {

/// What is known of the optical output as the listener wants it.
// uses-cert: stamp GOLD 5D87-EDF6-889C-AE09
struct OpticalWish {
    /// Whether the listener wants it on, whatever the transmitter answered.
    mixer::OutputPower wanted;
    /// It is wanted on and switching it on was refused.
    bool refused = false;
};

/// What of the stored sound the start holds back.
// uses-cert: stamp GOLD 1556-F0E0-0133-3F85
struct Withheld {
    /// Why it is held back.
    StartHold hold;
    /// The scene as stored, which the record keeps until a person changes
    /// the strips.
    ActiveScene recorded;
};

/// Scene, curve and what they come from.
// uses-cert: stamp GOLD CD98-A57F-1EDA-4332
struct PlayingSound {
    /// Every strip; the level of the speaker is not held here.
    mixer::MixScene scene;
    /// The named scene the strips are still the ones of, if any.
    std::optional<mixer::SceneId> named;
    /// The input of the source listened.
    MixerInput listening;
    /// The curve of the equalizer.
    EqCurve curve;
    /// The preset it comes from, if it is still one.
    std::optional<PresetId> preset;
    /// The optical output as wanted.
    OpticalWish optical;
    /// What the start kept closed, until a person changes the strips.
    std::optional<Withheld> withheld{};
};

}  // namespace dsp
