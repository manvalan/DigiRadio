// uses-cert: stamp-file GOLD B1AC-6A71-E0C5-2F79
/// @file
/// Decodes the content of a JSON string.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"

namespace api {

/// The text a string content stands for, in UTF-8. InvalidJson on a bad
/// escape, an escaped null character, a surrogate, a control character or
/// bytes that are not well-formed UTF-8.
[[nodiscard]] std::expected<std::string, ApiError> decodeJsonText(
    std::string_view raw);

}  // namespace api
