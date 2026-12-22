// uses-cert: stamp-file GOLD 7473-BDCA-2B1F-CE92
/// @file
/// The escapes of a string, surrogate pairs included.

#include <algorithm>
#include <charconv>

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

namespace {

/// The failure of an escape that stands for no character.
// uses-cert: stamp GOLD 4CEA-B44B-8453-E213
std::unexpected<SyntaxError> badEscape()
{
    return std::unexpected(SyntaxError::BadEscape);
}

/// Reads the four hexadecimal digits of a code unit.
// uses-cert: stamp GOLD 9189-2128-D3F1-4011
Character takeHexUnit(std::string_view &rest)
{
    const std::string_view digits = rest.substr(0, kHexDigits);
    const char *end = digits.data() + digits.size();
    std::uint32_t unit = 0;
    const auto read = std::from_chars(digits.data(), end, unit, kHexBase);
    if (read.ptr != end) {
        return badEscape();
    }
    if (digits.size() != kHexDigits) {
        return std::unexpected(SyntaxError::Truncated);
    }
    rest.remove_prefix(kHexDigits);
    return unit;
}

/// Moves past the start of the second half of a surrogate pair.
// uses-cert: stamp GOLD 1FF9-1E66-E884-A463
Step expectSecondEscape(std::string_view &rest)
{
    if (rest.starts_with(kUnicodePrefix)) {
        rest.remove_prefix(kUnicodePrefix.size());
        return {};
    }
    if (kUnicodePrefix.starts_with(rest)) {
        return std::unexpected(SyntaxError::Truncated);
    }
    return badEscape();
}

/// Reads the second half that must follow a first half.
// uses-cert: stamp GOLD 4846-0D34-A639-618C
Character takeLowHalf(std::string_view &rest, char32_t high)
{
    if (const Step opened = expectSecondEscape(rest); !opened) {
        return std::unexpected(opened.error());
    }
    const Character low = takeHexUnit(rest);
    if (low && (*low < kLowSurrogateFirst || *low > kLowSurrogateLast)) {
        return badEscape();
    }
    return low.transform([high](char32_t unit) -> char32_t {
        return kSupplementaryFirst +
               ((high - kHighSurrogateFirst) << kSurrogateBits) +
               (unit - kLowSurrogateFirst);
    });
}

/// Reads what follows the u: one unit, or a surrogate pair. The null
/// character is a character like any other (RFC 8259): a caller that hands
/// the decoded text to C code must refuse it where it decodes.
// uses-cert: stamp GOLD 865F-DB94-3834-8D6B
Character takeUnicode(std::string_view &rest)
{
    const Character unit = takeHexUnit(rest);
    if (!unit) {
        return unit;
    }
    if (*unit >= kLowSurrogateFirst && *unit <= kLowSurrogateLast) {
        return badEscape();
    }
    if (*unit >= kHighSurrogateFirst && *unit < kLowSurrogateFirst) {
        return takeLowHalf(rest, *unit);
    }
    return unit;
}

}  // namespace

// uses-cert: stamp GOLD 9868-8E6E-40DF-86C4
Character takeEscape(std::string_view &rest)
{
    rest.remove_prefix(1);
    if (rest.empty()) {
        return std::unexpected(SyntaxError::Truncated);
    }
    const char letter = rest.front();
    rest.remove_prefix(1);
    if (letter == kUnicodeLetter) {
        return takeUnicode(rest);
    }
    const auto found = std::ranges::find(kEscapes, letter, &Escape::letter);
    if (found == kEscapes.end()) {
        return badEscape();
    }
    return static_cast<char32_t>(found->symbol);
}

}  // namespace core::json::detail
