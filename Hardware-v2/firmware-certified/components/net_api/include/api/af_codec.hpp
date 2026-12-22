// uses-cert: stamp-file GOLD BF3D-F610-475A-9FB3
/// @file
/// The JSON of service following, as the legacy firmware.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/af_follow.hpp"
#include "api/api_error.hpp"
#include "radio/af_settings.hpp"

namespace api {

/// The change a body asks for. MissingField when it names neither setting;
/// otherwise every refusal is of a text or a value that cannot be taken.
[[nodiscard]] std::expected<radio::AfChange, ApiError> parseAfChange(
    std::string_view body);

/// Settings and counters.
[[nodiscard]] std::string serializeAfFollow(const AfFollowView& view);

}  // namespace api
