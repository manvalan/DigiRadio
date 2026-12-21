// uses-cert: stamp-file GOLD 2C30-C031-3709-0C58
/// @file
/// Decodes the content of a JSON string.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"

namespace api {

/// The text a string content stands for, in UTF-8. InvalidJson on a bad
/// escape, a surrogate or a control character.
[[nodiscard]] std::expected<std::string, ApiError> decodeJsonText(
    std::string_view raw);

}  // namespace api
