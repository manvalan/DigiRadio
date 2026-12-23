// uses-cert: stamp-file GOLD 42DF-5CEC-9F4A-9A97
/// @file
/// The answers of a command the platform refused or failed.
#pragma once

#include "boot/http_types.hpp"
#include "platform/platform_error.hpp"

namespace api {

/// 403 forbidden (Denied), 409 ota_in_progress, 409 charge_not_safe
/// (NotPowered) or 500 pin_error (any other).
[[nodiscard]] boot::HttpResponse platformFailureResponse(
    platform::PlatformError error);

}  // namespace api
