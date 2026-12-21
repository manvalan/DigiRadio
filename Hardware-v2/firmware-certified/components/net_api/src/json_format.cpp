// uses-cert: stamp-file GOLD FB59-BC41-B238-B6F9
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

// uses-cert: stamp GOLD A5A0-18E0-02D9-F7A5
std::string decimalText(double number, int decimals)
{
    if (!std::isfinite(number)) {
        return kNullLiteral;
    }
    std::array<char, kDecimalBufferSize> buffer{};
    const auto written = std::to_chars(
        buffer.data(), buffer.data() + buffer.size(), number,
        std::chars_format::fixed, decimals);
    return withoutTrailingZeros({buffer.data(), written.ptr});
}

}  // namespace api
