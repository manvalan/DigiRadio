// uses-cert: stamp-file GOLD 694C-04F4-2085-F875
/// @file
/// The records and the ports of the v6 sound: mixer scenes, equalizer and
/// outputs over the DSP task.
#pragma once

#include "dsp_ports/equalizer_adapter.hpp"
#include "dsp_ports/outputs_adapter.hpp"
#include "dsp_ports/scene_mixer_adapter.hpp"
#include "dsp_ports/selectable_inputs.hpp"
#include "dsp_ports/sound_records.hpp"

namespace firmware {

/// The ports of the v6 sound.
// uses-cert: stamp GOLD 2977-EE7E-4665-DED2
struct SoundV6Side {
    /// All must outlive the side; commands nothing.
    // uses-cert: stamp GOLD 3909-1D4D-AFFD-9A15
    SoundV6Side(const dsp_ports::DeskLink& desk, api::IMixer& speaker,
                dsp_ports::SoundRecords& records) noexcept
        : mixer({desk, speaker, records.scenes, inputs}),
          equalizer(desk, records.presets),
          outputs(desk, records.outputs) {}

    /// The inputs a scene may open.
    dsp_ports::SelectableInputs inputs{svc::kRoleSelectability};
    /// Mixer and scenes.
    dsp_ports::SceneMixerAdapter mixer;
    /// Equalizer and presets.
    dsp_ports::EqualizerAdapter equalizer;
    /// Outputs.
    dsp_ports::OutputsAdapter outputs;
};

}  // namespace firmware
