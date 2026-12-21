// uses-cert: stamp-file GOLD 6468-0FD9-75FB-1157
/// @file
/// Named values of the JSON recogniser (RFC 8259).
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace core::json {

/// Deepest nesting a caller may ask for; it bounds the stack of the
/// recogniser.
constexpr std::uint8_t kDeepestNesting = 16;

/// Most members of one container a caller may ask for.
constexpr std::uint16_t kMostMembers = 1024;

/// Characters that may separate two tokens.
constexpr std::string_view kWhitespace = " \t\r\n";

/// Characters of a decimal number.
constexpr std::string_view kDecimalDigits = "0123456789";

/// The words a value may be written as.
constexpr std::array<std::string_view, 3> kWords{"true", "false", "null"};

}  // namespace core::json
