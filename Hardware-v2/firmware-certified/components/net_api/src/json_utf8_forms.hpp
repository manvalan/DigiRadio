// uses-cert: stamp-file GOLD 4FFC-1226-EBDC-EAFA
/// @file
/// The well-formed UTF-8 sequences of more than one byte (RFC 3629).
#pragma once

#include <array>
#include <cstddef>

namespace api {

/// The values a byte may take, both ends accepted.
// uses-cert: stamp GOLD 8890-063D-0CEE-3A4B
struct ByteRange {
    /// Smallest accepted byte.
    unsigned char first;
    /// Largest accepted byte.
    unsigned char last;
};

/// One form of sequence. The bytes after the second are plain
/// continuation bytes.
// uses-cert: stamp GOLD 742E-C067-CE95-4CE3
struct Utf8Form {
    /// First bytes that start this form.
    ByteRange lead;
    /// Second bytes allowed, narrowed against overlong forms, surrogates
    /// and code points past the last one.
    ByteRange second;
    /// Bytes of the whole sequence.
    std::size_t length;
};

/// Any continuation byte.
constexpr ByteRange kContinuationBytes{0x80, 0xBF};

/// Every form of sequence.
constexpr std::array kUtf8Forms{
    Utf8Form{{0xC2, 0xDF}, kContinuationBytes, 2},
    Utf8Form{{0xE0, 0xE0}, {0xA0, 0xBF}, 3},
    Utf8Form{{0xE1, 0xEC}, kContinuationBytes, 3},
    Utf8Form{{0xED, 0xED}, {0x80, 0x9F}, 3},
    Utf8Form{{0xEE, 0xEF}, kContinuationBytes, 3},
    Utf8Form{{0xF0, 0xF0}, {0x90, 0xBF}, 4},
    Utf8Form{{0xF1, 0xF3}, kContinuationBytes, 4},
    Utf8Form{{0xF4, 0xF4}, {0x80, 0x8F}, 4}};

}  // namespace api
