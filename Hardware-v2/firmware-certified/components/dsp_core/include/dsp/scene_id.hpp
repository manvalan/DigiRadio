// uses-cert: stamp-file GOLD 343B-9457-45B6-EF61
/// @file
/// The name of a scene: one of the factory or one of the user.
#pragma once

#include <cstdint>
#include <variant>

#include "core/bounded.hpp"
#include "dsp/mix_scene_constants.hpp"

namespace dsp::mixer {

/// The scenes the radio ships with.
enum class FactoryScene : std::uint8_t {
    Radio,
    Bluetooth,
    WebRadio,
    RadioPlusPhone,
};

/// The place of a scene the user saved.
using UserSceneSlot = core::Bounded<std::uint8_t, UserSceneSlotRange>;

/// A factory scene or a user slot.
using SceneId = std::variant<FactoryScene, UserSceneSlot>;

}  // namespace dsp::mixer
