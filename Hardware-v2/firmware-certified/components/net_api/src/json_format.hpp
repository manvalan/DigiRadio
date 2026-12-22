// uses-cert: stamp-file GOLD 75D4-A741-0C0C-33E1
/// @file
/// Writes single values as JSON text.
#pragma once

#include <string>
#include <string_view>

#include "api/json_builder.hpp"

namespace api {

/// The text quoted as a JSON string, with every needed escape.
[[nodiscard]] std::string quotedText(std::string_view text);

/// The number with at most that many decimals and no exponent, or null.
[[nodiscard]] std::string decimalText(double number, int decimals);

/// The number in its style, or null.
[[nodiscard]] std::string styledText(FormattedNumber number);

}  // namespace api
