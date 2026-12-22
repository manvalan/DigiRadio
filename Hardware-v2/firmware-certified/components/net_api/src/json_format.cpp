// uses-cert: stamp-file GOLD 1748-3006-5156-57D3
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
// uses-cert: stamp GOLD B78E-09F2-87E8-D56D
void appendControl(std::string &out, unsigned char code)
{
    out += kControlEscape;
    out += kHexDigits[code / kHexBase];
    out += kHexDigits[code % kHexBase];
}

/// Appends one character of a string content.
// uses-cert: stamp GOLD 4DF3-FB3A-73A0-030F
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
// uses-cert: stamp GOLD 3ADE-F0A3-A44E-0BB6
std::string withoutTrailingZeros(std::string fixed)
{
    fixed.erase(fixed.find_last_not_of('0') + 1);
    if (fixed.ends_with('.')) {
        fixed.pop_back();
    }
    return fixed == "-0" ? "0" : fixed;
}

/// The number written by to_chars, with no change of its digits.
// uses-cert: stamp GOLD 0339-5F24-A0CA-3953
std::string printed(double number, std::chars_format format, int precision)
{
    std::array<char, kDecimalBufferSize> buffer{};
    const auto written = std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), number, format,
        precision);
    return {buffer.data(), written.ptr};
}

}  // namespace

// uses-cert: stamp GOLD 0CE3-EBA8-55CC-B4DD
std::string quotedText(std::string_view text)
{
    std::string quoted(1, kQuote);
    for (const char symbol : text) {
        appendCharacter(quoted, symbol);
    }
    quoted += kQuote;
    return quoted;
}

// uses-cert: stamp GOLD DD1A-9AA8-7EB1-CDC2
std::string decimalText(double number, int decimals)
{
    if (!std::isfinite(number)) {
        return kNullLiteral;
    }
    return withoutTrailingZeros(
        printed(number, std::chars_format::fixed, decimals));
}

// uses-cert: stamp GOLD F30D-D1E2-4CE0-53AD
std::string styledText(FormattedNumber number)
{
    if (!std::isfinite(number.value)) {
        return kNullLiteral;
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
