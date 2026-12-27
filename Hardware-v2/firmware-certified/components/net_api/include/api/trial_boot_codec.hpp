// uses-cert: stamp-file GOLD E3F1-9AB0-B24B-3BE1
/// @file
/// Bodies and answers of the routes of POWER_UP and of the DAB injection of
/// the trial image.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "api/trial_boot_control.hpp"

namespace api {

/// The body {"ibias","ibias_run","ctun","tr_size","arg9"}, any of them,
/// each a whole number of a byte; nothing when one is not.
[[nodiscard]] std::optional<TrialPowerUpValues> parseTrialPowerUp(
    std::string_view body);

/// The body {"mode":"auto"|"low"|"high"}; nothing for any other.
[[nodiscard]] std::optional<TrialInjectionMode> parseTrialInjection(
    std::string_view body);

/// {"factory":{...},"next":{...},"pending":{...},"fallback":null or
/// {"discarded":{...},"error":e},"applies":"next_power_on"}.
[[nodiscard]] std::string serializeTrialPowerUp(const TrialPowerUpView& view);

/// {"mode":"auto"|"low"|"high"}.
[[nodiscard]] std::string serializeTrialInjection(TrialInjectionMode mode);

}  // namespace api
