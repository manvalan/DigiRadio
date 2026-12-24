// uses-cert: stamp-file GOLD 6FA2-DDFC-13AD-7370
/// @file
/// One character as UTF-8 bytes.
#pragma once

#include <array>
#include <cstddef>

#include "radio/text_constants.hpp"

namespace radio {

/// The bytes of one character.
// uses-cert: stamp GOLD 695D-ADA4-63F2-94A1
struct Utf8Char {
    /// The bytes; only the first size count.
    std::array<char, kUtf8MaxBytes> bytes{};
    /// How many bytes the character takes.
    std::size_t size{0};
};

/// The character in UTF-8; U+FFFD for a surrogate or a value past the last
/// code point.
[[nodiscard]] Utf8Char encodeUtf8(char32_t codePoint) noexcept;

}  // namespace radio
