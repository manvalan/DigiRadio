// uses-cert: stamp-file GOLD 3F77-ECE6-ECD5-2C3C
/// @file
/// A string: its quotes and the characters between them.

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

// uses-cert: stamp GOLD 869C-8A22-F7BE-AA63
Character takeCharacter(std::string_view &rest)
{
    if (rest.empty()) {
        return std::unexpected(SyntaxError::Truncated);
    }
    if (rest.front() == kBackslash) {
        return takeEscape(rest);
    }
    if (static_cast<unsigned char>(rest.front()) < kFirstPlainByte) {
        return std::unexpected(SyntaxError::Unexpected);
    }
    return takeUtf8(rest);
}

// uses-cert: stamp GOLD 93A1-44B9-4DF3-94F2
std::expected<std::string_view, SyntaxError> scanString(
    std::string_view &rest)
{
    if (const Step opened = expectToken(rest, kQuote); !opened) {
        return std::unexpected(opened.error());
    }
    const std::string_view start = rest;
    while (!rest.starts_with(kQuote)) {
        if (const Character next = takeCharacter(rest); !next) {
            return std::unexpected(next.error());
        }
    }
    const std::string_view content =
        start.substr(0, start.size() - rest.size());
    rest.remove_prefix(1);
    return content;
}

}  // namespace core::json::detail
