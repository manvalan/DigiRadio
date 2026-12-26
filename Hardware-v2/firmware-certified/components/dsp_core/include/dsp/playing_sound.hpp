// uses-cert: stamp-file GOLD 13A6-AC09-F673-5E6F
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

/// Scene, curve and what they come from.
// uses-cert: stamp GOLD 138D-610F-1CDB-4026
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
    /// Whether the listener wants the optical output on, whatever the
    /// transmitter answered.
    mixer::OutputPower optical;
    /// The optical output is wanted on and switching it on was refused.
    bool opticalRefused = false;
};

}  // namespace dsp
