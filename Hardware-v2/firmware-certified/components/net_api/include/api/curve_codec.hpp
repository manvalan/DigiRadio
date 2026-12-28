// uses-cert: stamp-file GOLD 4722-0627-AD72-BC9D
/// @file
/// JSON of the curve of the DAB antenna.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/curve_views.hpp"

namespace api {

/// Body of POST /api/tuner/antenna-curve: {"channels":["6D",...]} with 1 to
/// kMaxCurveChannels names. An empty body, or one without "channels", asks
/// for the default channels. The names are checked by the port.
[[nodiscard]] std::expected<CurveChannels, ApiError> parseCurveRequest(
    std::string_view body);

/// Answer to GET /api/tuner/antenna-curve.
[[nodiscard]] std::string serializeCurve(const CurveJobView& curve);

/// Answer to apply and factory: the line in use.
[[nodiscard]] std::string serializeInUse(const VaractorInUseView& inUse);

}  // namespace api
