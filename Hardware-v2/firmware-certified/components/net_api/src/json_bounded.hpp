// uses-cert: stamp-file GOLD 6758-9A27-BDF0-D4C7
/// @file
/// Numbers of a request that are accepted only inside their own range.
#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "api/api_constants.hpp"
#include "api/api_error.hpp"
#include "api/json_value.hpp"

namespace api {

/// The whole number of a member; OutOfRange outside the range.
// uses-cert: stamp GOLD F5F8-DF32-80AB-CC0F
inline std::expected<std::int64_t, ApiError> integerWithin(
    const JsonObject &object, std::string_view name,
    const IntegerRange &range)
{
    const auto number = object.integer(name);
    if (number && (*number < range.min || *number > range.max)) {
        return std::unexpected(ApiError::OutOfRange);
    }
    return number;
}

/// Stores a number of a member; OutOfRange outside the range.
// uses-cert: stamp GOLD 648A-6266-6037-6A77
inline std::expected<void, ApiError> readWithin(const JsonObject &object,
                                                std::string_view name,
                                                const DecimalRange &range,
                                                double &out)
{
    const auto number = object.decimal(name);
    if (!number) {
        return std::unexpected(number.error());
    }
    if (*number < range.min || *number > range.max) {
        return std::unexpected(ApiError::OutOfRange);
    }
    out = *number;
    return {};
}

}  // namespace api
