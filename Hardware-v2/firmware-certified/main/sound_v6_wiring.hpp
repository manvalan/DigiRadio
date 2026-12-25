// uses-cert: stamp-file GOLD A653-E2F2-C14F-8A7D
/// @file
/// The records and the ports of the v6 sound: mixer scenes, equalizer and
/// outputs over the DSP task.
#pragma once

#include "dsp_ports/equalizer_adapter.hpp"
#include "dsp_ports/outputs_adapter.hpp"
#include "dsp_ports/scene_mixer_adapter.hpp"
#include "dsp_ports/sound_records.hpp"

namespace firmware {

/// The ports of the v6 sound.
// uses-cert: stamp GOLD C72A-E344-F328-AC12
struct SoundV6Side {
    /// All must outlive the side; commands nothing.
    // uses-cert: stamp GOLD 89E6-6E88-E72C-5E5A
    SoundV6Side(const dsp_ports::DeskLink& desk, api::IMixer& speaker,
                dsp_ports::SoundRecords& records) noexcept
        : mixer({desk, speaker, records.scenes}),
          equalizer(desk, records.presets),
          outputs(desk, records.outputs) {}

    /// Mixer and scenes.
    dsp_ports::SceneMixerAdapter mixer;
    /// Equalizer and presets.
    dsp_ports::EqualizerAdapter equalizer;
    /// Outputs.
    dsp_ports::OutputsAdapter outputs;
};

}  // namespace firmware
