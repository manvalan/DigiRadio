// uses-cert: stamp-file GOLD 3586-D343-361D-9B1E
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

/// Reads the second half that must follow a first half.
// uses-cert: stamp GOLD 438F-1F6C-DECF-FF37
Character takeLowHalf(std::string_view &rest, char32_t high)
{
    if (!rest.starts_with(kUnicodePrefix)) {
        if (kUnicodePrefix.starts_with(rest)) {
            return std::unexpected(SyntaxError::Truncated);
        }
        return badEscape();
    }
    rest.remove_prefix(kUnicodePrefix.size());
    const Character low = takeHexUnit(rest);
    if (!low) {
        return low;
    }
    if (*low < kLowSurrogateFirst || *low > kLowSurrogateLast) {
        return badEscape();
    }
    return kSupplementaryFirst +
           ((high - kHighSurrogateFirst) << kSurrogateBits) +
           (*low - kLowSurrogateFirst);
}

/// Reads what follows the u: one unit, or a surrogate pair. The null
/// character is refused because it would cut the text short for C code.
// uses-cert: stamp GOLD 6A85-8F86-6D7B-DF94
Character takeUnicode(std::string_view &rest)
{
    const Character unit = takeHexUnit(rest);
    if (!unit) {
        return unit;
    }
    if (*unit == 0 ||
        (*unit >= kLowSurrogateFirst && *unit <= kLowSurrogateLast)) {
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
