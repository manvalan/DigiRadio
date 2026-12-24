// uses-cert: stamp-file GOLD 1F00-B9DD-01E6-0D4A
/// @file
/// A string: its quotes and the characters between them.

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

// uses-cert: stamp GOLD A9EE-9C5D-7658-31FF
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

// uses-cert: stamp GOLD 3825-C0A5-537B-4E0E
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
