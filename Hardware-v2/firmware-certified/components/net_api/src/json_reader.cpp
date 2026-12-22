// uses-cert: stamp-file GOLD B6EF-00B1-7662-6F11
/// @file
/// Entry point of the JSON reader: the limits of a whole body.

#include "api/json_reader.hpp"

#include <utility>

#include "api/api_constants.hpp"
#include "boot/byte_size.hpp"
#include "json_cursor.hpp"
#include "json_scan.hpp"

namespace api {

namespace {

/// The object, unless something other than spaces follows it.
// uses-cert: stamp GOLD 7818-D6D4-9DCF-5CE3
std::expected<JsonObject, ApiError> wholeObject(
    JsonCursor &cursor, std::vector<JsonMember> members)
{
    cursor.skipSpaces();
    if (!cursor.rest().empty()) {
        return std::unexpected(ApiError::InvalidJson);
    }
    return JsonObject(std::move(members));
}

}  // namespace

// uses-cert: stamp GOLD 8718-4940-560C-2281
std::expected<JsonObject, ApiError> JsonReader::parse(
    std::string_view text, core::Size<core::bytes> limit)
{
    if (boot::byteSize(text.size()) > limit) {
        return std::unexpected(ApiError::TooLarge);
    }
    JsonCursor cursor(text);
    cursor.skipSpaces();
    if (cursor.peek() != kObjectOpen) {
        return std::unexpected(ApiError::InvalidJson);
    }
    return scanObject(cursor, 1).and_then([&cursor](auto members) {
        return wholeObject(cursor, std::move(members));
    });
}

}  // namespace api
