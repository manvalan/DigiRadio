// uses-cert: stamp-file GOLD F2C1-7B1A-CC26-3377
/// @file
/// Escapes and UTF-8 of a JSON string content.

#include "json_text.hpp"

#include <algorithm>
#include <charconv>

#include "api/api_constants.hpp"
#include "json_cursor.hpp"
#include "json_escapes.hpp"

namespace api {

namespace {

/// Appends the continuation byte with the lowest bits of a code point.
// uses-cert: stamp GOLD 0A9D-788B-411E-CAD9
void appendContinuation(std::string &out, unsigned bits)
{
    out += static_cast<char>(kUtf8Continuation | (bits & kUtf8PayloadMask));
}

/// Appends a code point of the basic plane as UTF-8.
// uses-cert: stamp GOLD 8445-FFC7-9E18-7DB6
void appendUtf8(std::string &out, unsigned point)
{
    if (point < kUtf8TwoByteFirst) {
        out += static_cast<char>(point);
        return;
    }
    if (point < kUtf8ThreeByteFirst) {
        out += static_cast<char>(kUtf8TwoByteLead |
                                 (point >> kUtf8PayloadBits));
    } else {
        out += static_cast<char>(kUtf8ThreeByteLead |
                                 (point >> (2 * kUtf8PayloadBits)));
        appendContinuation(out, point >> kUtf8PayloadBits);
    }
    appendContinuation(out, point);
}

/// The code point written by the four digits at the cursor.
// uses-cert: stamp GOLD 126F-1478-D55D-AC86
std::expected<unsigned, ApiError> readCodePoint(JsonCursor &cursor)
{
    const std::string_view digits = cursor.rest().substr(0, kCodePointDigits);
    const char *end = digits.data() + digits.size();
    unsigned point = 0;
    const auto read = std::from_chars(digits.data(), end, point, kHexBase);
    if (digits.size() != kCodePointDigits || read.ptr != end) {
        return std::unexpected(ApiError::InvalidJson);
    }
    if (point >= kSurrogateFirst && point <= kSurrogateLast) {
        return std::unexpected(ApiError::InvalidJson);
    }
    cursor.advance(kCodePointDigits);
    return point;
}

/// Appends the character of the escape whose letter is at the cursor.
// uses-cert: stamp GOLD 20A1-8631-1880-492B
std::expected<void, ApiError> appendEscape(JsonCursor &cursor,
                                           std::string &out)
{
    const char letter = cursor.peek();
    cursor.advance();
    if (letter == kUnicodeEscape) {
        return readCodePoint(cursor).transform(
            [&out](unsigned point) { appendUtf8(out, point); });
    }
    const auto found =
        std::ranges::find(kJsonEscapes, letter, &JsonEscape::letter);
    if (found == kJsonEscapes.end()) {
        return std::unexpected(ApiError::InvalidJson);
    }
    out += found->symbol;
    return {};
}

/// Appends the next character of the content, decoding an escape.
// uses-cert: stamp GOLD 30F9-AD80-8938-19A6
std::expected<void, ApiError> appendNext(JsonCursor &cursor, std::string &out)
{
    const char symbol = cursor.peek();
    cursor.advance();
    if (symbol == kEscape) {
        return appendEscape(cursor, out);
    }
    if (static_cast<unsigned char>(symbol) < kFirstPlainCharacter) {
        return std::unexpected(ApiError::InvalidJson);
    }
    out += symbol;
    return {};
}

}  // namespace

// uses-cert: stamp GOLD DD06-DF62-704E-5E09
std::expected<std::string, ApiError> decodeJsonText(std::string_view raw)
{
    std::string decoded;
    JsonCursor cursor(raw);
    while (!cursor.rest().empty()) {
        if (const auto step = appendNext(cursor, decoded); !step) {
            return std::unexpected(step.error());
        }
    }
    return decoded;
}

}  // namespace api
