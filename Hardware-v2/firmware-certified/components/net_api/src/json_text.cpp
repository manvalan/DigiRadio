// uses-cert: stamp-file GOLD 1AE8-4F5A-E0A0-6A94
/// @file
/// Escapes and UTF-8 of a JSON string content.

#include "json_text.hpp"

#include <algorithm>
#include <charconv>

#include "api/api_constants.hpp"
#include "json_cursor.hpp"
#include "json_escapes.hpp"
#include "json_utf8_forms.hpp"

namespace api {

namespace {

/// Whether a byte is one of the range.
// uses-cert: stamp GOLD 383E-E019-9E09-8F89
bool isWithin(char byte, ByteRange range)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= range.first && value <= range.last;
}

/// Whether the text starts with a whole sequence of the form, its first
/// byte already matched.
// uses-cert: stamp GOLD 7B46-CFB4-7DB2-B420
bool continuesAs(std::string_view text, const Utf8Form &form)
{
    if (text.size() < form.length || !isWithin(text[1], form.second)) {
        return false;
    }
    return std::ranges::all_of(
        text.substr(2, form.length - 2),
        [](char byte) { return isWithin(byte, kContinuationBytes); });
}

/// Bytes of the well-formed character the text starts with, or zero.
// uses-cert: stamp GOLD 3A52-7E08-5F35-3F85
std::size_t utf8Length(std::string_view text)
{
    if (static_cast<unsigned char>(text.front()) < kUtf8TwoByteFirst) {
        return 1;
    }
    const auto form = std::ranges::find_if(kUtf8Forms, [&](const auto &each) {
        return isWithin(text.front(), each.lead);
    });
    if (form == kUtf8Forms.end() || !continuesAs(text, *form)) {
        return 0;
    }
    return form->length;
}

/// Whether the whole text is well-formed UTF-8.
// uses-cert: stamp GOLD 8143-46FF-8363-DE57
bool isWellFormedUtf8(std::string_view text)
{
    while (!text.empty()) {
        const std::size_t length = utf8Length(text);
        if (length == 0) {
            return false;
        }
        text.remove_prefix(length);
    }
    return true;
}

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

/// Whether a text may not hold the code point: the null character, which
/// would cut the text short for C code, or half of a surrogate pair.
// uses-cert: stamp GOLD 70A8-8AFB-F69B-8BDC
bool isRefusedCodePoint(unsigned point)
{
    return point == 0 ||
           (point >= kSurrogateFirst && point <= kSurrogateLast);
}

/// The code point written by the four digits at the cursor.
// uses-cert: stamp GOLD 0ED9-2899-2B94-C082
std::expected<unsigned, ApiError> readCodePoint(JsonCursor &cursor)
{
    const std::string_view digits = cursor.rest().substr(0, kCodePointDigits);
    const char *end = digits.data() + digits.size();
    unsigned point = 0;
    const auto read = std::from_chars(digits.data(), end, point, kHexBase);
    if (digits.size() != kCodePointDigits || read.ptr != end) {
        return std::unexpected(ApiError::InvalidJson);
    }
    if (isRefusedCodePoint(point)) {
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

// uses-cert: stamp GOLD D3B8-2528-F3C8-7399
std::expected<std::string, ApiError> decodeJsonText(std::string_view raw)
{
    // Escapes are ASCII, so the raw bytes can be checked before decoding.
    if (!isWellFormedUtf8(raw)) {
        return std::unexpected(ApiError::InvalidJson);
    }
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
