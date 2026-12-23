// uses-cert: stamp-file GOLD BCC3-C5B3-9144-F631
/// @file
/// JSON of the timer routes.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "core/quantity.hpp"
#include "svc/sleep_messages.hpp"

namespace api {

/// The request of {"minutes":N}: 0 cancels, a length of svc::SleepMinutes
/// starts; anything else is refused.
[[nodiscard]] std::expected<svc::SleepRequest, ApiError> parseSleepRequest(
    std::string_view body);

/// {"active":…,"seconds_left":N}; active while time is left.
[[nodiscard]] std::string serializeSleepState(core::Delay<core::s> left);

}  // namespace api
