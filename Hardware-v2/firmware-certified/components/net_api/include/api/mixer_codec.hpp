// uses-cert: stamp-file GOLD C0C4-0B24-1E70-29DF
/// @file
/// JSON of /api/audio/mixer.
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "api/api_error.hpp"
#include "api/json_builder.hpp"
#include "api/level_meters.hpp"
#include "api/mixer.hpp"
#include "core/quantity.hpp"
#include "dsp/mixer_change.hpp"

namespace api {

/// The members of the body of GET, to nest in another answer.
[[nodiscard]] JsonBuilder mixerBody(
    const MixerView& view, const std::optional<DspVuView>& meters);

/// Body of GET: every strip with what it lets be done; the meters of the
/// inputs are null when there are none. A strip that cannot be muted says
/// "muted" only if it is an input.
[[nodiscard]] std::string serializeMixer(
    const MixerView& view, const std::optional<DspVuView>& meters);

/// A number of dB as a body gives it, not yet checked.
// uses-cert: stamp GOLD E69C-B9EE-D10A-0AC8
struct ReadDecibels {
    /// Value in dB.
    double db;
};

/// The level of that number, to the tenth, held within what a level of the
/// mixer can carry. OutOfRange for NaN and both infinities.
[[nodiscard]] std::expected<core::Level<core::ddB>, ApiError> mixerLevelOf(
    ReadDecibels read);

/// The changes of a PUT: "inputs" and "outputs", each optional but not both,
/// of objects with an "id" and "level_db", "muted" or both. MissingField
/// without a change; OutOfRange for an unknown id or one given twice.
[[nodiscard]] std::expected<std::vector<dsp::MixerChange>, ApiError>
parseMixerChanges(std::string_view body);

}  // namespace api
