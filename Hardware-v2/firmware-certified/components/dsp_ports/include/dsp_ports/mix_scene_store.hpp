// uses-cert: stamp-file GOLD A40D-81FE-BB40-25C3
/// @file
/// The scenes the user saves, one key per slot.
#pragma once

#include <cstdint>

#include "dsp/mix_scene.hpp"
#include "dsp/scene_id.hpp"
#include "dsp/scene_record.hpp"
#include "dsp_ports/slot_store.hpp"
#include "dsp_ports/sound_store_constants.hpp"

namespace dsp_ports {

/// How the scene slots are stored.
// uses-cert: stamp GOLD FB77-75DE-BDF9-F845
struct SceneSlotFormat {
    /// What a slot holds.
    using Value = dsp::mixer::MixScene;
    /// Its number.
    using Slot = dsp::mixer::UserSceneSlot;
    /// Its bytes.
    using Record = dsp::SceneRecord;
    /// The key of every slot.
    static constexpr const auto& kKeys = kMixSceneKeys;
    /// The number of the first slot.
    static constexpr std::uint8_t kFirstSlot =
        dsp::mixer::UserSceneSlotRange::kMin;
};

/// The user's scenes.
using MixSceneStore = SlotStore<SceneSlotFormat>;

}  // namespace dsp_ports
