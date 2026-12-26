// uses-cert: stamp-file GOLD 7927-E18B-861A-B83E
/// @file
/// JSON of /api/audio/mixer/scenes.
#pragma once

#include <string>
#include <string_view>

#include "api/scene_mixer.hpp"
#include "api/sound_refusals.hpp"

namespace api {

/// Body of GET: the scene that plays, the factory ones and the slots.
[[nodiscard]] std::string serializeSceneShelf(const SceneShelfView& shelf);

/// The scene of a POST: {"kind":"factory","id":..} or
/// {"kind":"user","slot":n}. UnknownScene for an id or a slot that is not
/// there; OutOfRange of ApiError for another kind.
[[nodiscard]] Parsed<dsp::mixer::SceneId> parseSceneRecall(
    std::string_view body);

/// The slot of a PUT (save) or a DELETE: {"slot":n}. ReadOnly for a body of
/// kind "factory", UnknownScene for a slot that is not there.
[[nodiscard]] Parsed<dsp::mixer::UserSceneSlot> parseSceneSlot(
    std::string_view body);

}  // namespace api
