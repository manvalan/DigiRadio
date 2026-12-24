// uses-cert: stamp-file GOLD 99B5-AEB8-C71B-549A
/// @file
/// UTF-8 encoding of one character.

#include "radio/utf8_char.hpp"

#include <cstdint>

namespace radio {

namespace {

/// The code point, or U+FFFD when it is no character.
// uses-cert: stamp GOLD DDA4-A67A-4B15-7207
char32_t characterOf(char32_t codePoint) noexcept
{
    const bool surrogate =
        codePoint >= kSurrogateFirst && codePoint <= kSurrogateLast;
    return surrogate || codePoint > kLastCodePoint ? kReplacementChar
                                                   : codePoint;
}

/// Bytes the character takes.
// uses-cert: stamp GOLD FD4A-9805-0834-30DE
std::size_t lengthOf(char32_t codePoint) noexcept
{
    std::size_t length = 1;
    while (length < kUtf8MaxBytes &&
           codePoint >= kUtf8LowestOfLength[length]) {
        ++length;
    }
    return length;
}

}  // namespace

// uses-cert: stamp GOLD 8F52-BE51-D42E-C1F4
Utf8Char encodeUtf8(char32_t codePoint) noexcept
{
    char32_t rest = characterOf(codePoint);
    Utf8Char out;
    out.size = lengthOf(rest);
    for (std::size_t index = out.size - 1; index > 0; --index) {
        out.bytes[index] =
            static_cast<char>(kUtf8TailTag | (rest & kUtf8TailBits));
        rest >>= kUtf8TailWidth;
    }
    out.bytes[0] = static_cast<char>(kUtf8LeadTag[out.size - 1] | rest);
    return out;
}

}  // namespace radio
