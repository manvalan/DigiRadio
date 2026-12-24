// uses-cert: stamp-file GOLD 4C60-2B5A-5D8C-5861
/// @file
/// Sizes and text format of an EUI-64. This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace storage {

/// Bytes of an EUI-64.
constexpr std::size_t kEui64Bytes = 8;
/// Characters of each byte in text: two digits and a separator.
constexpr std::size_t kEui64CharsPerByte = 3;
/// Characters of the text, the terminating NUL included.
constexpr std::size_t kEui64TextSize = 24;
/// Bits of one hexadecimal digit.
constexpr std::uint8_t kHexDigitBits = 4;
/// Mask of the low hexadecimal digit of a byte.
constexpr std::uint8_t kHexDigitMask = 0x0F;
/// Digits in lower case.
constexpr char kHexDigits[] = "0123456789abcdef";
/// Separator between two bytes.
constexpr char kEui64Separator = ':';

}  // namespace storage
