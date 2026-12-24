// uses-cert: stamp-file GOLD 3BE0-1A1C-2D11-C67D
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

/// {"active":…,"seconds_left":N,"minutes":M}; active while time is left.
/// M is the length chosen, zero with no sleep.
[[nodiscard]] std::string serializeSleepState(
    core::Delay<core::s> left, core::Delay<svc::minute> chosen);

}  // namespace api
