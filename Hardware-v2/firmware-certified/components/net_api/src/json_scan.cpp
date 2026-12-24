// uses-cert: stamp-file GOLD D312-AF34-B8BF-1033
/// @file
/// Recursive descent over a JSON text, bounded by the depth limit.

#include "json_scan.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <utility>

#include "api/api_constants.hpp"
#include "json_text.hpp"

namespace api {

namespace {

/// Outcome of a step that reads and returns nothing.
using ScanStep = std::expected<void, ApiError>;

/// Outcome of reading one value.
using ScannedValue = std::expected<JsonValue, ApiError>;

/// A literal word and the kind of value it writes.
// uses-cert: stamp GOLD ABC0-1226-CE8C-E609
struct JsonLiteral {
    /// The word as written.
    std::string_view word;
    /// Kind of the value.
    JsonKind kind;
};

/// Every literal word.
constexpr std::array kLiterals{
    JsonLiteral{kTrueLiteral, JsonKind::True},
    JsonLiteral{kFalseLiteral, JsonKind::False},
    JsonLiteral{kNullLiteral, JsonKind::Null}};

ScannedValue scanValue(JsonCursor &cursor, std::size_t depth);

/// The failure of a text that is not JSON.
// uses-cert: stamp GOLD F078-BC29-60FA-3C66
std::unexpected<ApiError> invalid()
{
    return std::unexpected(ApiError::InvalidJson);
}

/// Moves past a wanted token.
// uses-cert: stamp GOLD B926-1869-83FC-C4A9
ScanStep skipToken(JsonCursor &cursor, char token)
{
    if (cursor.peek() != token) {
        return invalid();
    }
    cursor.advance();
    return {};
}

/// Moves past at least one digit.
// uses-cert: stamp GOLD F7E8-A463-ECF3-C0C5
ScanStep skipDigits(JsonCursor &cursor)
{
    const std::string_view rest = cursor.rest();
    const std::size_t count =
        std::min(rest.find_first_not_of(kDigits), rest.size());
    if (count == 0) {
        return invalid();
    }
    cursor.advance(count);
    return {};
}

/// Moves past the whole part of a number, which has no leading zero.
// uses-cert: stamp GOLD AE83-F3FA-2303-FA3B
ScanStep skipWholePart(JsonCursor &cursor)
{
    if (cursor.peek() == '0') {
        cursor.advance();
        return {};
    }
    return skipDigits(cursor);
}

/// Moves past the fraction of a number, when there is one.
// uses-cert: stamp GOLD D10F-C11C-6EE8-CDCF
ScanStep skipFraction(JsonCursor &cursor)
{
    if (cursor.peek() != '.') {
        return {};
    }
    cursor.advance();
    return skipDigits(cursor);
}

/// Moves past the exponent of a number, when there is one.
// uses-cert: stamp GOLD 0412-3416-484C-FDC8
ScanStep skipExponent(JsonCursor &cursor)
{
    if (cursor.peek() != 'e' && cursor.peek() != 'E') {
        return {};
    }
    cursor.advance();
    if (cursor.peek() == '+' || cursor.peek() == '-') {
        cursor.advance();
    }
    return skipDigits(cursor);
}

/// Reads a number.
// uses-cert: stamp GOLD 1909-836D-F4ED-764A
ScannedValue scanNumber(JsonCursor &cursor)
{
    const std::string_view start = cursor.rest();
    if (cursor.peek() == '-') {
        cursor.advance();
    }
    return skipWholePart(cursor)
        .and_then([&cursor] { return skipFraction(cursor); })
        .and_then([&cursor] { return skipExponent(cursor); })
        .transform([&cursor, start] {
            return JsonValue(JsonKind::Number, cursor.readSince(start));
        });
}

/// The length of a string content up to its closing quote, or npos.
// uses-cert: stamp GOLD F7FB-DF84-C4B4-28B6
std::size_t contentLength(std::string_view afterQuote)
{
    std::size_t length = 0;
    while (length < afterQuote.size() && afterQuote[length] != kQuote) {
        length += afterQuote[length] == kEscape ? 2 : 1;
    }
    return length < afterQuote.size() ? length : std::string_view::npos;
}

/// Reads a string and returns its content, still escaped.
// uses-cert: stamp GOLD F2F1-9ABA-B496-4575
std::expected<std::string_view, ApiError> scanQuoted(JsonCursor &cursor)
{
    if (const auto opened = skipToken(cursor, kQuote); !opened) {
        return invalid();
    }
    const std::size_t length = contentLength(cursor.rest());
    if (length == std::string_view::npos) {
        return invalid();
    }
    const std::string_view content = cursor.rest().substr(0, length);
    cursor.advance(length + 1);
    return content;
}

/// Reads a text value, checking that it can be decoded.
// uses-cert: stamp GOLD 9D24-B5C5-9A57-C931
ScannedValue scanText(JsonCursor &cursor)
{
    const auto content = scanQuoted(cursor);
    if (!content || !decodeJsonText(*content)) {
        return invalid();
    }
    return JsonValue(JsonKind::Text, *content);
}

/// Reads true, false or null.
// uses-cert: stamp GOLD 34B2-80B4-D9EF-64AA
ScannedValue scanLiteral(JsonCursor &cursor)
{
    for (const JsonLiteral &literal : kLiterals) {
        if (cursor.rest().starts_with(literal.word)) {
            const std::string_view start = cursor.rest();
            cursor.advance(literal.word.size());
            return JsonValue(literal.kind, cursor.readSince(start));
        }
    }
    return invalid();
}

/// Reads a value that holds no other value.
// uses-cert: stamp GOLD 216B-3D60-0861-4074
ScannedValue scanScalar(JsonCursor &cursor)
{
    const char first = cursor.peek();
    if (first == kQuote) {
        return scanText(cursor);
    }
    if (first == '-' || (first >= '0' && first <= '9')) {
        return scanNumber(cursor);
    }
    return scanLiteral(cursor);
}

/// Reads an object or an array and returns its whole text.
// uses-cert: stamp GOLD 5B49-C892-E655-D117
ScannedValue scanContainer(JsonCursor &cursor, std::size_t depth)
{
    if (depth > kMaxDepth) {
        return std::unexpected(ApiError::TooLarge);
    }
    const std::string_view start = cursor.rest();
    if (cursor.peek() == kObjectOpen) {
        return scanObject(cursor, depth).transform([&](const auto &) {
            return JsonValue(JsonKind::Object, cursor.readSince(start));
        });
    }
    return scanArray(cursor, depth).transform([&](const auto &) {
        return JsonValue(JsonKind::Array, cursor.readSince(start));
    });
}

/// Reads any value found inside a container of the given depth.
// uses-cert: stamp GOLD 62D0-927D-1244-5C6B
ScannedValue scanValue(JsonCursor &cursor, std::size_t depth)
{
    const char first = cursor.peek();
    if (first == kObjectOpen || first == kArrayOpen) {
        return scanContainer(cursor, depth + 1);
    }
    return scanScalar(cursor);
}

/// Moves past the comma after an item; the closing token stays.
// uses-cert: stamp GOLD 99C2-BCD5-6ED9-A6B3
ScanStep skipSeparator(JsonCursor &cursor, char close)
{
    cursor.skipSpaces();
    if (cursor.peek() == close) {
        return {};
    }
    if (const auto comma = skipToken(cursor, kItemSeparator); !comma) {
        return comma;
    }
    cursor.skipSpaces();
    if (cursor.peek() == close) {
        return invalid();
    }
    return {};
}

/// Reads the items of a container, from its opening to its closing token.
template <typename ReadItem>
// uses-cert: stamp GOLD 7F76-0C63-0A6E-BF65
ScanStep scanItems(JsonCursor &cursor, char close, ReadItem readItem)
{
    cursor.advance();
    cursor.skipSpaces();
    while (cursor.peek() != close) {
        const ScanStep step = readItem().and_then(
            [&cursor, close] { return skipSeparator(cursor, close); });
        if (!step) {
            return step;
        }
    }
    cursor.advance();
    return {};
}

/// Reads a member name and the colon after it.
// uses-cert: stamp GOLD 68A5-DBA8-1060-7FBD
std::expected<std::string, ApiError> scanName(JsonCursor &cursor)
{
    const auto content = scanQuoted(cursor);
    if (!content) {
        return invalid();
    }
    cursor.skipSpaces();
    if (const auto colon = skipToken(cursor, kNameSeparator); !colon) {
        return invalid();
    }
    cursor.skipSpaces();
    return decodeJsonText(*content);
}

/// Adds a member whose name is new, within the member limit.
// uses-cert: stamp GOLD 92F1-30D2-53D3-E13E
ScanStep addMember(std::vector<JsonMember> &members, JsonMember member)
{
    if (members.size() == kMaxMembers) {
        return std::unexpected(ApiError::TooLarge);
    }
    if (std::ranges::contains(members, member.name, &JsonMember::name)) {
        return invalid();
    }
    members.push_back(std::move(member));
    return {};
}

/// Reads one member into the list.
// uses-cert: stamp GOLD 37DE-8EA8-3662-D794
ScanStep scanMember(JsonCursor &cursor, std::size_t depth,
                    std::vector<JsonMember> &members)
{
    auto name = scanName(cursor);
    if (!name) {
        return std::unexpected(name.error());
    }
    return scanValue(cursor, depth).and_then([&](const JsonValue &value) {
        return addMember(members, {std::move(*name), value});
    });
}

}  // namespace

// uses-cert: stamp GOLD 5B1F-7A62-A926-556E
std::expected<std::vector<JsonMember>, ApiError> scanObject(
    JsonCursor &cursor, std::size_t depth)
{
    std::vector<JsonMember> members;
    return scanItems(cursor, kObjectClose,
                     [&] { return scanMember(cursor, depth, members); })
        .transform([&members] { return std::move(members); });
}

// uses-cert: stamp GOLD 8E59-26A3-C500-9BFF
std::expected<std::vector<JsonValue>, ApiError> scanArray(
    JsonCursor &cursor, std::size_t depth)
{
    std::vector<JsonValue> elements;
    return scanItems(cursor, kArrayClose,
                     [&] {
                         return scanValue(cursor, depth)
                             .transform([&elements](const JsonValue &value) {
                                 elements.push_back(value);
                             });
                     })
        .transform([&elements] { return std::move(elements); });
}

}  // namespace api
