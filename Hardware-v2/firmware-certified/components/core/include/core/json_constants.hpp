// uses-cert: stamp-file GOLD F49D-92C9-825D-A727
/// @file
/// Named values of the JSON recogniser (RFC 8259).
#pragma once

#include <array>
#include <cstddef>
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

/// First byte value that may stand unescaped in a string.
constexpr unsigned char kFirstPlainByte = 0x20;

/// The token that opens an object.
constexpr char kObjectOpen = '{';

/// The token that closes an object.
constexpr char kObjectClose = '}';

/// The token that opens an array.
constexpr char kArrayOpen = '[';

/// The token that closes an array.
constexpr char kArrayClose = ']';

/// The token between two items of a container.
constexpr char kItemSeparator = ',';

/// The token between a member name and its value.
constexpr char kNameSeparator = ':';

/// The token that opens and closes a string.
constexpr char kQuote = '"';

/// The token that starts an escape.
constexpr char kBackslash = '\\';

/// The letter of the escape written as four hexadecimal digits.
constexpr char kUnicodeLetter = 'u';

/// How a four-digit escape starts.
constexpr std::string_view kUnicodePrefix = "\\u";

/// Hexadecimal digits of a four-digit escape.
constexpr std::size_t kHexDigits = 4;

/// Base of those digits.
constexpr int kHexBase = 16;

/// A letter after the backslash and the character it stands for.
// uses-cert: stamp GOLD A71B-B4CA-2D4D-C045
struct Escape {
    /// Letter written after the backslash.
    char letter;
    /// Character the escape stands for.
    char symbol;
};

/// Every one-letter escape.
constexpr std::array kEscapes{
    Escape{'"', '"'},  Escape{'\\', '\\'}, Escape{'/', '/'},
    Escape{'n', '\n'}, Escape{'t', '\t'},  Escape{'r', '\r'},
    Escape{'b', '\b'}, Escape{'f', '\f'}};

/// First code unit of the first half of a surrogate pair.
constexpr char32_t kHighSurrogateFirst = 0xD800;

/// First code unit of the second half.
constexpr char32_t kLowSurrogateFirst = 0xDC00;

/// Last code unit of the second half.
constexpr char32_t kLowSurrogateLast = 0xDFFF;

/// First code point written as a surrogate pair.
constexpr char32_t kSupplementaryFirst = 0x10000;

/// Bits each half of a surrogate pair carries.
constexpr unsigned kSurrogateBits = 10;

/// The values a byte may take, both ends accepted.
// uses-cert: stamp GOLD D47B-6A9A-9B0D-7888
struct ByteRange {
    /// Smallest accepted byte.
    unsigned char first;
    /// Largest accepted byte.
    unsigned char last;
};

/// One form of UTF-8 sequence (RFC 3629). The bytes after the second are
/// plain continuation bytes.
// uses-cert: stamp GOLD 3ED5-50AA-9FA9-C600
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
constexpr ByteRange kContinuation{0x80, 0xBF};

/// Every form of more than one byte.
constexpr std::array kUtf8Forms{
    Utf8Form{{0xC2, 0xDF}, kContinuation, 2},
    Utf8Form{{0xE0, 0xE0}, {0xA0, 0xBF}, 3},
    Utf8Form{{0xE1, 0xEC}, kContinuation, 3},
    Utf8Form{{0xED, 0xED}, {0x80, 0x9F}, 3},
    Utf8Form{{0xEE, 0xEF}, kContinuation, 3},
    Utf8Form{{0xF0, 0xF0}, {0x90, 0xBF}, 4},
    Utf8Form{{0xF1, 0xF3}, kContinuation, 4},
    Utf8Form{{0xF4, 0xF4}, {0x80, 0x8F}, 4}};

/// First byte value that is not a character by itself.
constexpr unsigned char kFirstNonAscii = 0x80;

/// Payload bits of the first byte, before shifting by the length.
constexpr unsigned kLeadPayload = 0x7F;

/// Payload bits of a continuation byte.
constexpr unsigned kContinuationPayload = 0x3F;

/// Bits a continuation byte carries.
constexpr unsigned kContinuationBits = 6;

}  // namespace core::json
