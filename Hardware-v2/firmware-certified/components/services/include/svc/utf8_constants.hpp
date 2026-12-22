// uses-cert: stamp-file GOLD 99FB-18E5-77F9-CA23
/// @file
/// Byte ranges of well-formed UTF-8 (RFC 3629) and of control characters.
#pragma once

#include <array>
#include <cstddef>

namespace svc {

/// One form of a UTF-8 sequence: the range of its first byte, the range of
/// its second byte and its length. Later bytes are plain continuations.
// uses-cert: stamp GOLD CD18-69C9-8800-A4E4
struct Utf8Form {
    unsigned char leadLow;
    unsigned char leadHigh;
    unsigned char secondLow;
    unsigned char secondHigh;
    std::size_t length;
};

/// The well-formed sequences: no overlong form, no surrogate, nothing
/// above U+10FFFF.
inline constexpr std::array<Utf8Form, 9> kUtf8Forms{{
    {0x00, 0x7F, 0x00, 0x00, 1},
    {0xC2, 0xDF, 0x80, 0xBF, 2},
    {0xE0, 0xE0, 0xA0, 0xBF, 3},
    {0xE1, 0xEC, 0x80, 0xBF, 3},
    {0xED, 0xED, 0x80, 0x9F, 3},
    {0xEE, 0xEF, 0x80, 0xBF, 3},
    {0xF0, 0xF0, 0x90, 0xBF, 4},
    {0xF1, 0xF3, 0x80, 0xBF, 4},
    {0xF4, 0xF4, 0x80, 0x8F, 4},
}};

/// Range of a continuation byte.
inline constexpr unsigned char kUtf8ContinuationLow = 0x80;
inline constexpr unsigned char kUtf8ContinuationHigh = 0xBF;

/// Bytes below this one, and the delete byte, are control characters.
inline constexpr unsigned char kFirstPrintableByte = 0x20;
inline constexpr unsigned char kDeleteByte = 0x7F;

}  // namespace svc
