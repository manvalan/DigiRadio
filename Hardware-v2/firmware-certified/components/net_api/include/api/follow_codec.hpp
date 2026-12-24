// uses-cert: stamp-file GOLD 73B4-9DA2-E55A-7842
/// @file
/// JSON of the alternate frequency following and of the signal quality.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/follow_views.hpp"

namespace api {

/// Body of POST /api/tuner/af: "enabled" and "dab_return_min", at least one.
/// MissingField with neither; InvalidJson for any other refusal, as the
/// legacy firmware names them.
[[nodiscard]] std::expected<AfSettings, ApiError> parseAfSettings(
    std::string_view body);

/// Answer to GET and POST /api/tuner/af.
[[nodiscard]] std::string serializeAfStats(const AfStatsView& stats);

/// Answer to GET /api/tuner/signal.
[[nodiscard]] std::string serializeSignalQuality(
    const SignalQualityView& signal);

}  // namespace api
