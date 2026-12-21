// uses-cert: stamp-file GOLD 0174-D00E-E2CB-93DF
/// @file
/// The grammar of JSON objects, arrays and values.
#pragma once

#include <cstddef>
#include <expected>
#include <vector>

#include "api/api_error.hpp"
#include "api/json_value.hpp"
#include "json_cursor.hpp"

namespace api {

/// Reads the object that starts at the cursor, at the given depth.
[[nodiscard]] std::expected<std::vector<JsonMember>, ApiError> scanObject(
    JsonCursor &cursor, std::size_t depth);

/// Reads the array that starts at the cursor, at the given depth.
[[nodiscard]] std::expected<std::vector<JsonValue>, ApiError> scanArray(
    JsonCursor &cursor, std::size_t depth);

}  // namespace api
