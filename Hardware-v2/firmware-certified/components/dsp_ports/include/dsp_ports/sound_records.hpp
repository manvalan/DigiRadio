// uses-cert: stamp-file GOLD 65FE-9009-FD2B-1632
/// @file
/// The records of the v6 sound the user writes on request.
#pragma once

#include <algorithm>

#include "dsp_ports/eq_preset_store.hpp"
#include "dsp_ports/mix_scene_store.hpp"
#include "dsp_ports/output_settings_store.hpp"
#include "svc/key_value_store.hpp"

namespace dsp_ports {

/// Scenes and presets of the user, and what each output has of its own.
// uses-cert: stamp GOLD BC37-7FCE-F3C1-1412
struct SoundRecords {
    /// The store must outlive them.
    // uses-cert: stamp GOLD FB35-0A60-BD37-2902
    explicit SoundRecords(svc::IKeyValueStore& store) noexcept
        : scenes(store), presets(store), outputs(store) {}

    /// The worst condition among all the records, as last read or written.
    // uses-cert: stamp GOLD DC5D-1546-730A-A3C1
    [[nodiscard]] StoredCondition worst() const
    {
        return std::max({scenes.worst(), presets.worst(), outputs.worst()});
    }

    /// Scenes of the user.
    MixSceneStore scenes;
    /// Presets of the user.
    EqPresetStore presets;
    /// Correction and delay of the outputs.
    OutputSettingsStore outputs;
};

}  // namespace dsp_ports
