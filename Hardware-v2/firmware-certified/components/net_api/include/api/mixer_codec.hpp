// uses-cert: stamp-file GOLD CDFB-4B1A-7F73-4292
/// @file
/// JSON of /api/audio/mixer.
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "api/api_error.hpp"
#include "api/level_meters.hpp"
#include "api/mixer.hpp"
#include "dsp/mixer_change.hpp"

namespace api {

/// Body of GET: every strip with what it lets be done; the meters of the
/// inputs are null when there are none. A strip that cannot be muted says
/// "muted" only if it is an input.
[[nodiscard]] std::string serializeMixer(
    const MixerView& view, const std::optional<DspVuView>& meters);

/// The changes of a PUT: "inputs" and "outputs", each optional but not both,
/// of objects with an "id" and "level_db", "muted" or both. MissingField
/// without a change; OutOfRange for an unknown id or one given twice.
[[nodiscard]] std::expected<std::vector<dsp::MixerChange>, ApiError>
parseMixerChanges(std::string_view body);

}  // namespace api
