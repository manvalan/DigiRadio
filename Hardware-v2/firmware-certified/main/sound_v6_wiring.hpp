// uses-cert: stamp-file GOLD F5A1-E421-2D7D-3938
/// @file
/// The records and the ports of the v6 sound: mixer scenes, equalizer and
/// outputs over the DSP task.
#pragma once

#include "dsp_ports/equalizer_adapter.hpp"
#include "dsp_ports/outputs_adapter.hpp"
#include "dsp_ports/scene_mixer_adapter.hpp"

namespace firmware {

/// The records of the v6 sound in the store of the services.
// uses-cert: stamp GOLD 2817-F04F-004A-5A0B
struct SoundRecords {
    /// The store must outlive them.
    // uses-cert: stamp GOLD 058B-F3C4-BB97-2932
    explicit SoundRecords(svc::IKeyValueStore& store) noexcept
        : scenes(store), presets(store), outputs(store) {}

    /// Scenes of the user.
    dsp_ports::MixSceneStore scenes;
    /// Presets of the user.
    dsp_ports::EqPresetStore presets;
    /// Correction and delay of the outputs.
    dsp_ports::OutputSettingsStore outputs;
};

/// Records and ports.
// uses-cert: stamp GOLD 7CAA-0EDD-E700-FB0D
struct SoundV6Side {
    /// All must outlive the side; commands nothing.
    // uses-cert: stamp GOLD 5E6F-D10A-B99E-43C5
    SoundV6Side(const dsp_ports::DeskLink& desk, api::IMixer& speaker,
                svc::IKeyValueStore& store) noexcept
        : records(store),
          mixer({desk, speaker, records.scenes}),
          equalizer(desk, records.presets),
          outputs(desk, records.outputs) {}

    /// What is written only on request.
    SoundRecords records;
    /// Mixer and scenes.
    dsp_ports::SceneMixerAdapter mixer;
    /// Equalizer and presets.
    dsp_ports::EqualizerAdapter equalizer;
    /// Outputs.
    dsp_ports::OutputsAdapter outputs;
};

}  // namespace firmware
