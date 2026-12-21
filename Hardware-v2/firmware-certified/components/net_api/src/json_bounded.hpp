// uses-cert: stamp-file GOLD B7E1-9121-D740-E6A7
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
// uses-cert: stamp GOLD C2BD-C50F-201D-2EB9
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

}  // namespace api
