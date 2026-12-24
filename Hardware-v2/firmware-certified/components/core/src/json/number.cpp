// uses-cert: stamp-file GOLD 9DFC-4FCA-066A-1F4F
/// @file
/// The grammar of a number: sign, whole part, fraction and exponent.

#include <algorithm>

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

namespace {

/// Moves past the character when it is one of the choices.
// uses-cert: stamp GOLD C60E-E51E-5C13-81B6
void skipOneOf(std::string_view &rest, std::string_view choices)
{
    if (!rest.empty() && choices.contains(rest.front())) {
        rest.remove_prefix(1);
    }
}

/// Moves past one digit or more.
// uses-cert: stamp GOLD EE0F-58B0-183B-D4C0
Step digitRun(std::string_view &rest)
{
    const std::size_t count =
        std::min(rest.find_first_not_of(kDecimalDigits), rest.size());
    if (count == 0) {
        return refusal(rest);
    }
    rest.remove_prefix(count);
    return {};
}

/// The whole part: a lone zero, or digits that do not start with one.
// uses-cert: stamp GOLD EFD2-DFF7-C3B8-3BB4
Step wholePart(std::string_view &rest)
{
    if (rest.starts_with('0')) {
        rest.remove_prefix(1);
        return {};
    }
    return digitRun(rest);
}

/// The point and the digits after it, when written.
// uses-cert: stamp GOLD 596B-0AD0-9D60-4D85
Step fractionPart(std::string_view &rest)
{
    if (!rest.starts_with('.')) {
        return {};
    }
    rest.remove_prefix(1);
    return digitRun(rest);
}

/// The power of ten, when written.
// uses-cert: stamp GOLD 93FA-8083-B6D6-D82F
Step exponentPart(std::string_view &rest)
{
    if (!rest.starts_with('e') && !rest.starts_with('E')) {
        return {};
    }
    rest.remove_prefix(1);
    skipOneOf(rest, "+-");
    return digitRun(rest);
}

}  // namespace

// uses-cert: stamp GOLD DD7A-8573-CF9E-97C4
Step scanNumber(std::string_view &rest)
{
    skipOneOf(rest, "-");
    return wholePart(rest)
        .and_then([&rest] { return fractionPart(rest); })
        .and_then([&rest] { return exponentPart(rest); });
}

}  // namespace core::json::detail
