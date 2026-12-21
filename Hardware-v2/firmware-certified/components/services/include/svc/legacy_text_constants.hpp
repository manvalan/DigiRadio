// uses-cert: stamp-file GOLD E3E7-FE69-C478-15D9
/// @file
/// JSON escapes the legacy firmware understood, and the UTF-8 layout used to
/// write a \u code.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace svc {

/// A one-letter escape and the character it stands for.
// uses-cert: stamp GOLD EE9F-602F-AF05-E8A2
struct LegacyEscape {
    /// The letter after the backslash.
    char letter;
    /// The character it stands for.
    char value;
};

inline constexpr std::array<LegacyEscape, 8> kLegacyEscapes{{
    {'"', '"'},
    {'\\', '\\'},
    {'/', '/'},
    {'b', '\b'},
    {'f', '\f'},
    {'n', '\n'},
    {'r', '\r'},
    {'t', '\t'},
}};

/// A \u escape: its prefix, its hexadecimal digits and its whole length.
inline constexpr char kUnicodePrefix[] = "\\u";
inline constexpr std::size_t kUnicodePrefixChars = 2;
inline constexpr std::size_t kUnicodeDigits = 4;
inline constexpr std::size_t kUnicodeEscapeChars = 6;
inline constexpr int kHexBase = 16;

/// Surrogate pairs of UTF-16.
inline constexpr char32_t kHighSurrogateFirst = 0xD800;
inline constexpr char32_t kLowSurrogateFirst = 0xDC00;
inline constexpr char32_t kSurrogateEnd = 0xE000;
inline constexpr unsigned kSurrogateBits = 10;
inline constexpr char32_t kSupplementaryFirst = 0x10000;

/// How a code is written in UTF-8: codes below `limit` use a first byte
/// marked `lead` followed by `tails` continuation bytes.
// uses-cert: stamp GOLD 6060-3D80-0807-0248
struct Utf8Writing {
    char32_t limit;
    char32_t lead;
    unsigned tails;
};

inline constexpr std::array<Utf8Writing, 4> kUtf8Writings{{
    {0x80, 0x00, 0},
    {0x800, 0xC0, 1},
    {0x10000, 0xE0, 2},
    {0x110000, 0xF0, 3},
}};

/// Payload bits of a continuation byte, their mask and its marker.
inline constexpr unsigned kUtf8TailBits = 6;
inline constexpr char32_t kUtf8TailMask = 0x3F;
inline constexpr char32_t kUtf8TailMark = 0x80;

}  // namespace svc
