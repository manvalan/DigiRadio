// uses-cert: stamp-file GOLD 934B-231E-AD39-5BFC
/// @file
/// Writes single values as JSON text.
#pragma once

#include <string>
#include <string_view>

namespace api {

/// The text quoted as a JSON string, with every needed escape.
[[nodiscard]] std::string quotedText(std::string_view text);

/// The number with at most that many decimals and no exponent, or null.
[[nodiscard]] std::string decimalText(double number, int decimals);

}  // namespace api
