// uses-cert: stamp-file GOLD E53F-DBCE-F151-69E2
/// @file
/// Steps of the recogniser. A step reads from the front of the text still
/// to be read and moves it forward.
#pragma once

#include <expected>
#include <string_view>

#include "core/json.hpp"

namespace core::json::detail {

/// Outcome of a step that returns nothing.
using Step = std::expected<void, SyntaxError>;

/// Why the text cannot go on: it is over, or it holds the wrong thing.
[[nodiscard]] std::unexpected<SyntaxError> refusal(std::string_view rest);

/// Moves past the token when the text starts with it.
[[nodiscard]] Step expectToken(std::string_view &rest, char token);

/// Moves past the whitespace before the next token.
void skipWhitespace(std::string_view &rest);

/// Moves past one number.
[[nodiscard]] Step scanNumber(std::string_view &rest);

/// Moves past true, false or null.
[[nodiscard]] Step scanWord(std::string_view &rest);

}  // namespace core::json::detail
