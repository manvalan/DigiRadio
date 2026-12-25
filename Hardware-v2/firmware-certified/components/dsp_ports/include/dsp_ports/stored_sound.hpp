// uses-cert: stamp-file GOLD 80D6-EFB2-7CA7-3D30
/// @file
/// The sound of the records: read at start-up, written as it changes.
#pragma once

#include <optional>

#include "dsp/active_sound_state.hpp"
#include "dsp/output_settings.hpp"
#include "dsp/playing_sound.hpp"
#include "dsp/sound_seed.hpp"
#include "dsp/sound_values.hpp"
#include "dsp_ports/active_sound_store.hpp"
#include "dsp_ports/eq_preset_store.hpp"
#include "dsp_ports/mix_scene_store.hpp"
#include "dsp_ports/output_settings_store.hpp"

namespace dsp_ports {

/// The records the start-up sound is built from. All must outlive it.
// uses-cert: stamp GOLD FF7C-B670-9E90-73A8
struct SoundSources {
    /// The state last active, already loaded.
    const ActiveSoundStore& active;
    /// Scenes of the user.
    MixSceneStore& scenes;
    /// Presets of the user.
    EqPresetStore& presets;
    /// Correction and delay of the outputs.
    OutputSettingsStore& outputs;
    /// The saved source; never the beep.
    dsp::SourceIndex source;
};

/// The sound to hand to the DSP task before it starts.
// uses-cert: stamp GOLD CC9A-0483-00C1-22B6
struct StartSound {
    /// Strips, curve, optical and corrections.
    dsp::SoundSeed sound;
    /// The delay of the optical output, when one was asked.
    std::optional<dsp::ToslinkDelay> delay;
};

/// The stored sound, after reading every record of the user. A scene or
/// preset of the user that cannot be read is the factory one; so is a
/// correction that cannot be taken, flat.
[[nodiscard]] StartSound startSound(const SoundSources& sources);

/// The words of the numbers kept for an output, when they are all taken.
[[nodiscard]] std::optional<dsp::SpeakerCorrection> correctionOf(
    dsp::MixerOutput output, const dsp::ImportedCorrection& imported);

/// What of the playing sound is kept.
[[nodiscard]] dsp::ActiveSoundState activeStateOf(
    const dsp::PlayingSound& playing);

}  // namespace dsp_ports
