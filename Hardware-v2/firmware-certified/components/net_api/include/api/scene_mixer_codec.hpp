// uses-cert: stamp-file GOLD 5B98-B6DA-3D17-4356
/// @file
/// JSON of /api/audio/mixer on program v6: all the v5.1 body has, plus
/// routing, power, headroom and scene.
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "api/level_meters.hpp"
#include "api/scene_mixer.hpp"
#include "api/sound_refusals.hpp"
#include "dsp/scene_change.hpp"

namespace api {

/// Body of GET. The meters of the inputs are null when there are none.
[[nodiscard]] std::string serializeSceneMixer(
    const SceneMixerView& view, const std::optional<DspVuView>& meters);

/// The changes of a PUT: "inputs" and "outputs", each optional but not both,
/// of objects with an "id" and at least one of "level_db" (or the equal pair
/// "level_l_db" and "level_r_db"), "muted" and, for an output, "routing" and
/// "power". OutOfRange of ApiError for an unknown id or word, an id given
/// twice or a pair that disagrees with "level_db"; the refusals are
/// OutOfRange for a level no strip takes and UnpairedLevels.
[[nodiscard]] Parsed<std::vector<dsp::mixer::scene::SceneChange>>
parseSceneChanges(std::string_view body);

}  // namespace api
