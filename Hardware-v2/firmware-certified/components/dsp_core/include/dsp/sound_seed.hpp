// uses-cert: stamp-file GOLD A264-9FC2-9A57-A22F
/// @file
/// The sound the radio starts with, from what was stored.
#pragma once

#include "dsp/audio_settings.hpp"

#include <array>
#include <optional>

#include "dsp/eq_preset.hpp"
#include "dsp/mix_scene.hpp"
#include "dsp/mixer_types.hpp"
#include "dsp/scene_id.hpp"
#include "dsp/speaker_correction.hpp"

namespace dsp {

/// The corrections of the outputs, in the order of MixerOutput.
using Corrections = std::array<SpeakerCorrection, kMixerStripCount>;

/// What is handed to the desk before the task starts.
// uses-cert: stamp GOLD 4AFE-002A-1724-8A18
struct SoundSeed {
    /// The strips wanted.
    mixer::MixScene scene;
    /// The scene they came from; empty for strips of their own.
    std::optional<mixer::SceneId> named;
    /// The curve wanted.
    EqCurve curve;
    /// The preset it came from; empty for a curve of its own.
    std::optional<PresetId> preset;
    /// Whether the optical output was on.
    mixer::OutputPower optical;
    /// The saved source; never the beep.
    SourceIndex source;
    /// What each output is corrected with.
    Corrections corrections;
};

}  // namespace dsp
