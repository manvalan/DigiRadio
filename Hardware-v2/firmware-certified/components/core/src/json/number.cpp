// uses-cert: stamp-file GOLD 9E6E-38D7-4074-E0CB
/// @file
/// The grammar of a number: sign, whole part, fraction and exponent.

#include <algorithm>

#include "core/json_constants.hpp"
#include "scan.hpp"

namespace core::json::detail {

namespace {

/// Moves past the character when it is one of the choices.
// uses-cert: stamp GOLD 468E-2E2A-E46F-7F21
void skipOneOf(std::string_view &rest, std::string_view choices)
{
    if (!rest.empty() && choices.contains(rest.front())) {
        rest.remove_prefix(1);
    }
}

/// Moves past one digit or more.
// uses-cert: stamp GOLD 6EE8-D5D7-4543-869E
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
// uses-cert: stamp GOLD A3C2-9839-01BE-71C3
Step wholePart(std::string_view &rest)
{
    if (rest.starts_with('0')) {
        rest.remove_prefix(1);
        return {};
    }
    return digitRun(rest);
}

/// The point and the digits after it, when written.
// uses-cert: stamp GOLD 0E05-07E9-EF6C-604E
Step fractionPart(std::string_view &rest)
{
    if (!rest.starts_with('.')) {
        return {};
    }
    rest.remove_prefix(1);
    return digitRun(rest);
}

/// The power of ten, when written.
// uses-cert: stamp GOLD 80E3-9A93-3C8F-586A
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

// uses-cert: stamp GOLD 18B7-2F91-828E-DBF4
Step scanNumber(std::string_view &rest)
{
    skipOneOf(rest, "-");
    return wholePart(rest)
        .and_then([&rest] { return fractionPart(rest); })
        .and_then([&rest] { return exponentPart(rest); });
}

}  // namespace core::json::detail
