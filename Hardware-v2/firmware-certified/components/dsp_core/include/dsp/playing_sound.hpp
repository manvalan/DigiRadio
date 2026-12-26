// uses-cert: stamp-file GOLD B22A-968D-E374-F133
/// @file
/// The sound the program plays, as the DSP task publishes it.
#pragma once

#include <optional>

#include "dsp/eq_curve.hpp"
#include "dsp/eq_preset.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/scene_id.hpp"

namespace dsp {

/// What is known of the optical output as the listener wants it.
// uses-cert: stamp GOLD 5D87-EDF6-889C-AE09
struct OpticalWish {
    /// Whether the listener wants it on, whatever the transmitter answered.
    mixer::OutputPower wanted;
    /// It is wanted on and switching it on was refused.
    bool refused = false;
};

/// Scene, curve and what they come from.
// uses-cert: stamp GOLD DF1C-9E79-AC74-2593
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
};

}  // namespace dsp
