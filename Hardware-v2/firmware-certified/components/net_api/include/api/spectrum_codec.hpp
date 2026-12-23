// uses-cert: stamp-file GOLD 3D37-0F9A-298C-FAAC
/// @file
/// JSON of the band sweep.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/spectrum_views.hpp"

namespace api {

/// Body of POST /api/tuner/spectrum: {"band":"fm"|"dab"}. Any refusal is
/// the same to the app, which the endpoint answers "invalid_band".
[[nodiscard]] std::expected<TunerBand, ApiError> parseSpectrumRequest(
    std::string_view body);

/// Answer to GET /api/tuner/spectrum.
[[nodiscard]] std::string serializeSpectrum(const SpectrumView& sweep);

}  // namespace api
