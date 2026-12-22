// uses-cert: stamp-file GOLD 2AD0-A2A0-8B9C-E0E0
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
