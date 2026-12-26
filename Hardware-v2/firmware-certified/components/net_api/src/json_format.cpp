// uses-cert: stamp-file GOLD 0FF6-96D1-540F-ECCC
/// @file
/// Escaping of texts and formatting of decimal numbers.

#include "json_format.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>

#include "api/api_constants.hpp"
#include "json_escapes.hpp"

namespace api {

namespace {

/// Appends a control character that has no one-letter escape.
// uses-cert: stamp GOLD 7F81-B5FE-B040-B49B
void appendControl(std::string &out, unsigned char code)
{
    out += kControlEscape;
    out += kHexDigits[code / kHexBase];
    out += kHexDigits[code % kHexBase];
}

/// Appends one character of a string content.
// uses-cert: stamp GOLD 4FC2-7E3A-C0F2-5C47
void appendCharacter(std::string &out, char symbol)
{
    const auto found =
        std::ranges::find(kJsonEscapes, symbol, &JsonEscape::symbol);
    // The slash has an escape that JSON does not require.
    if (found != kJsonEscapes.end() && symbol != '/') {
        out += kEscape;
        out += found->letter;
    } else if (static_cast<unsigned char>(symbol) < kFirstPlainCharacter) {
        appendControl(out, static_cast<unsigned char>(symbol));
    } else {
        out += symbol;
    }
}

/// Drops the zeros that end a fraction, and the point left alone.
// uses-cert: stamp GOLD A97D-7AD0-E5BD-C051
std::string withoutTrailingZeros(std::string fixed)
{
    fixed.erase(fixed.find_last_not_of('0') + 1);
    if (fixed.ends_with('.')) {
        fixed.pop_back();
    }
    return fixed == "-0" ? "0" : fixed;
}

/// The number written by to_chars, with no change of its digits.
// uses-cert: stamp GOLD 3AFB-38A6-22DE-3548
std::string printed(double number, std::chars_format format, int precision)
{
    std::array<char, kDecimalBufferSize> buffer{};
    const auto written = std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), number, format,
        precision);
    return {buffer.data(), written.ptr};
}

/// The fewest digits from which from_chars reads the same number back.
// uses-cert: stamp GOLD 8784-3E28-957D-49E1
std::string shortest(double number)
{
    std::array<char, kDecimalBufferSize> buffer{};
    const auto written = std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), number);
    return {buffer.data(), written.ptr};
}

}  // namespace

// uses-cert: stamp GOLD DD55-B4B5-6196-E7EF
std::string quotedText(std::string_view text)
{
    std::string quoted(1, kQuote);
    for (const char symbol : text) {
        appendCharacter(quoted, symbol);
    }
    quoted += kQuote;
    return quoted;
}

// uses-cert: stamp GOLD C97E-F73D-A429-B5C3
std::string decimalText(double number, int decimals)
{
    if (!std::isfinite(number)) {
        return kNullLiteral;
    }
    return withoutTrailingZeros(
        printed(number, std::chars_format::fixed, decimals));
}

// uses-cert: stamp GOLD 45B8-6F36-6568-CB81
std::string styledText(FormattedNumber number)
{
    if (!std::isfinite(number.value)) {
        return kNullLiteral;
    }
    if (number.style == NumberStyle::Exact) {
        return shortest(number.value);
    }
    if (number.style == NumberStyle::General) {
        return printed(number.value, std::chars_format::general,
                       kGeneralDigits);
    }
    return printed(number.value, std::chars_format::fixed,
                   number.style == NumberStyle::OneDecimal ? 1
                                                           : kMaxDecimals);
}

}  // namespace api
