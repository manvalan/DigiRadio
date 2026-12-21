// uses-cert: stamp-file GOLD C09A-D72C-B549-C1A6
/// @file
/// Reads the JSON body of a request.
#pragma once

#include <concepts>
#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/json_value.hpp"

namespace api {

/// Turns a request body into an object, or says why it cannot.
// uses-cert: stamp GOLD 391B-0ADB-9407-973D
class JsonReader {
public:
    /// The object of the body. It views the text, which must outlive it.
    /// TooLarge: body, nesting or members over the limits. InvalidJson:
    /// anything that is not one JSON object with different member names.
    [[nodiscard]] static std::expected<JsonObject, ApiError> parse(
        std::string_view text);

    /// Refuses a temporary string, which the object would outlive.
    static void parse(std::same_as<std::string> auto &&) = delete;
};

}  // namespace api
