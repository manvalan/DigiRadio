// uses-cert: stamp-file GOLD 8EAB-7CB1-80E0-CB80
/// @file
/// Members of the crystal bodies that the measure and the job share.
#pragma once

#include <expected>
#include <string_view>

#include "api/api_error.hpp"
#include "api/crystal_views.hpp"
#include "api/json_builder.hpp"
#include "api/json_value.hpp"

namespace api {

/// A frequency of a station; OutOfRange outside the FM range.
[[nodiscard]] std::expected<core::Frequency<core::kHz>, ApiError>
fmStationOf(const JsonObject& body, std::string_view name);

/// Adds the three values of a crystal calibration.
void addCrystalChange(JsonBuilder& body, const CrystalChange& change);

}  // namespace api
