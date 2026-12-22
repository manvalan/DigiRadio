// uses-cert: stamp-file GOLD 17BA-D19B-243D-9AE5
/// @file
/// Reads the JSON body of a request.
#pragma once

#include <concepts>
#include <expected>
#include <string>
#include <string_view>

#include "api/api_constants.hpp"
#include "api/api_error.hpp"
#include "api/json_value.hpp"
#include "core/quantity.hpp"

namespace api {

/// Turns a request body into an object, or says why it cannot.
// uses-cert: stamp GOLD 1087-A02E-339F-6E8F
class JsonReader {
public:
    /// The object of the body. It views the text, which must outlive it.
    /// TooLarge: a body over the limit, nesting or members over theirs.
    /// InvalidJson: anything that is not one JSON object with different
    /// member names.
    [[nodiscard]] static std::expected<JsonObject, ApiError> parse(
        std::string_view text,
        core::Size<core::bytes> limit = kMaxBodyBytes);

    /// Refuses a temporary string, which the object would outlive.
    static void parse(std::same_as<std::string> auto &&) = delete;

    /// The same refusal when a limit is given.
    static void parse(std::same_as<std::string> auto &&,
                      core::Size<core::bytes>) = delete;
};

}  // namespace api
