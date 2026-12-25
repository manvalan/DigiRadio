// uses-cert: stamp-file GOLD 3420-BE3A-9A18-14F0
/// @file
/// The word the health card says for a touch.
#pragma once

#include <string_view>

#include "button/button_types.hpp"

namespace button {

/// The word of the outcome, from kToggleWords.
[[nodiscard]] std::string_view wordOf(ToggleOutcome outcome) noexcept;

}  // namespace button
