// uses-cert: stamp-file GOLD AF11-A85E-299A-967E
/// @file
/// Bodies of the enhancement and beep routes.
#pragma once

#include <expected>
#include <string_view>

#include "api/api_error.hpp"
#include "api/enhancement_control.hpp"

namespace api {

/// The level of {"level":0..100}.
[[nodiscard]] std::expected<EnhanceLevel, ApiError> parseEnhanceLevel(
    std::string_view body);

/// The state of {"enabled":true|false}.
[[nodiscard]] std::expected<BeepState, ApiError> parseBeep(
    std::string_view body);

}  // namespace api
