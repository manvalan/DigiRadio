// uses-cert: stamp-file GOLD F57E-3E33-B725-A8EA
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
// uses-cert: stamp GOLD 1F18-7CD4-CE68-C30E
bool isWithin(char byte, ByteRange range)
{
    const auto value = static_cast<unsigned char>(byte);
    return value >= range.first && value <= range.last;
}

/// Whether the text starts with a whole sequence of the form, its first
/// byte already matched.
// uses-cert: stamp GOLD 9D5E-BC9F-88C8-6DC2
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
// uses-cert: stamp GOLD 591A-6B73-7FFD-E4D6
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
// uses-cert: stamp GOLD 9950-4E75-0E50-9D89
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
// uses-cert: stamp GOLD 889D-F129-9432-F2AE
void appendContinuation(std::string &out, unsigned bits)
{
    out += static_cast<char>(kUtf8Continuation | (bits & kUtf8PayloadMask));
}

/// Appends a code point of the basic plane as UTF-8.
// uses-cert: stamp GOLD 35AD-A88E-E6A1-02F9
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
// uses-cert: stamp GOLD 6AD5-0AA7-2338-B13E
bool isRefusedCodePoint(unsigned point)
{
    return point == 0 ||
           (point >= kSurrogateFirst && point <= kSurrogateLast);
}

/// The code point written by the four digits at the cursor.
// uses-cert: stamp GOLD E9BF-9332-AAA4-72D3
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
// uses-cert: stamp GOLD 83AE-B85F-678F-6779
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
// uses-cert: stamp GOLD 5141-3EBF-F50D-8157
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

// uses-cert: stamp GOLD 22B9-40C6-ADE8-C9B4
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
