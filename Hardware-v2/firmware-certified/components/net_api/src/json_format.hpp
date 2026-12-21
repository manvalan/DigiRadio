// uses-cert: stamp-file GOLD 6C0B-BABB-9738-AD45
/// @file
/// Writes single values as JSON text.
#pragma once

#include <string>
#include <string_view>

namespace api {

/// The text quoted as a JSON string, with every needed escape.
[[nodiscard]] std::string quotedText(std::string_view text);

/// The number with at most two decimals and no exponent, or null.
[[nodiscard]] std::string decimalText(double number);

}  // namespace api
