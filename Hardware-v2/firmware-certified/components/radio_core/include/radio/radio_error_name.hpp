// uses-cert: stamp-file GOLD BD44-C604-1AA1-45D2
/// @file
/// Stable names of the radio errors, as diagnostics show them.
#pragma once

#include <string_view>

#include "radio/radio_error.hpp"

namespace radio {

/// Lower-case name of the error. The names are part of the health card:
/// clients match on them, so they do not change.
[[nodiscard]] std::string_view radioErrorName(RadioError error) noexcept;

}  // namespace radio
