// uses-cert: stamp-file GOLD C8C3-BCD9-CEB6-2D11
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

/// Outcome of reading one character of a string.
using Character = std::expected<char32_t, SyntaxError>;

/// Reads the UTF-8 sequence at the front, which is not empty.
[[nodiscard]] Character takeUtf8(std::string_view &rest);

/// Reads the escape whose backslash is at the front.
[[nodiscard]] Character takeEscape(std::string_view &rest);

/// Reads the next character of a string content, raw or escaped.
[[nodiscard]] Character takeCharacter(std::string_view &rest);

/// Reads a whole string and returns its content, still escaped.
[[nodiscard]] std::expected<std::string_view, SyntaxError> scanString(
    std::string_view &rest);

}  // namespace core::json::detail
