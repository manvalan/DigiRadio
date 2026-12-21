// uses-cert: stamp-file GOLD D5C9-FD16-BBA0-A8AD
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
// uses-cert: stamp GOLD EE28-79CC-293C-53DC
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
// uses-cert: stamp GOLD 2C3B-7223-B8FA-8D31
std::unexpected<ApiError> invalid()
{
    return std::unexpected(ApiError::InvalidJson);
}

/// Moves past a wanted token.
// uses-cert: stamp GOLD B607-A950-C425-466D
ScanStep skipToken(JsonCursor &cursor, char token)
{
    if (cursor.peek() != token) {
        return invalid();
    }
    cursor.advance();
    return {};
}

/// Moves past at least one digit.
// uses-cert: stamp GOLD DB97-466A-6605-B15C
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
// uses-cert: stamp GOLD 9CD3-253A-2972-1399
ScanStep skipWholePart(JsonCursor &cursor)
{
    if (cursor.peek() == '0') {
        cursor.advance();
        return {};
    }
    return skipDigits(cursor);
}

/// Moves past the fraction of a number, when there is one.
// uses-cert: stamp GOLD 59D0-E221-041F-54A4
ScanStep skipFraction(JsonCursor &cursor)
{
    if (cursor.peek() != '.') {
        return {};
    }
    cursor.advance();
    return skipDigits(cursor);
}

/// Moves past the exponent of a number, when there is one.
// uses-cert: stamp GOLD C0E1-D174-C373-0A8D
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
// uses-cert: stamp GOLD 88AF-B666-6D95-4BED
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
// uses-cert: stamp GOLD 4478-4B40-6EE9-4E0F
std::size_t contentLength(std::string_view afterQuote)
{
    std::size_t length = 0;
    while (length < afterQuote.size() && afterQuote[length] != kQuote) {
        length += afterQuote[length] == kEscape ? 2 : 1;
    }
    return length < afterQuote.size() ? length : std::string_view::npos;
}

/// Reads a string and returns its content, still escaped.
// uses-cert: stamp GOLD 1231-4031-AF17-389D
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
// uses-cert: stamp GOLD 562A-C067-6454-80F5
ScannedValue scanText(JsonCursor &cursor)
{
    const auto content = scanQuoted(cursor);
    if (!content || !decodeJsonText(*content)) {
        return invalid();
    }
    return JsonValue(JsonKind::Text, *content);
}

/// Reads true, false or null.
// uses-cert: stamp GOLD F7C6-C41B-F532-2EA6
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
// uses-cert: stamp GOLD D651-6772-7014-D3C4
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
// uses-cert: stamp GOLD DFE1-D154-562A-5A0F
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
// uses-cert: stamp GOLD 66D1-7B57-BFC5-61D3
ScannedValue scanValue(JsonCursor &cursor, std::size_t depth)
{
    const char first = cursor.peek();
    if (first == kObjectOpen || first == kArrayOpen) {
        return scanContainer(cursor, depth + 1);
    }
    return scanScalar(cursor);
}

/// Moves past the comma after an item; the closing token stays.
// uses-cert: stamp GOLD 8BC5-B9E7-9855-EBC7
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
// uses-cert: stamp GOLD 2C0E-DB9F-34D9-D36E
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
// uses-cert: stamp GOLD 7203-F1F1-F73A-F58C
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
// uses-cert: stamp GOLD C2D9-1569-7D2D-8F3A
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
// uses-cert: stamp GOLD C0BE-023A-87DB-B291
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

// uses-cert: stamp GOLD 9B09-AE28-9435-C796
std::expected<std::vector<JsonMember>, ApiError> scanObject(
    JsonCursor &cursor, std::size_t depth)
{
    std::vector<JsonMember> members;
    return scanItems(cursor, kObjectClose,
                     [&] { return scanMember(cursor, depth, members); })
        .transform([&members] { return std::move(members); });
}

// uses-cert: stamp GOLD 068E-B533-2FCF-D6FD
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
