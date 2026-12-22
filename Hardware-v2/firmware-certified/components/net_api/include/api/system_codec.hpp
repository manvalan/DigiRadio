// uses-cert: stamp-file GOLD 964C-9454-7842-938B
/// @file
/// JSON of the system routes.
#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "api/api_error.hpp"
#include "api/standby_control.hpp"

namespace api {

/// The state of {"state":"on"|"standby"}; an unknown word is InvalidJson,
/// as the legacy firmware answered it.
[[nodiscard]] std::expected<PowerState, ApiError> parsePowerState(
    std::string_view body);

/// {"state":"on"} or {"state":"standby"}.
[[nodiscard]] std::string serializePowerState(PowerState state);

}  // namespace api
