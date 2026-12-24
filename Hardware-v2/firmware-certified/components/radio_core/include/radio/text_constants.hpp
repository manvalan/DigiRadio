// uses-cert: stamp-file GOLD 3EE3-8894-2261-35ED
/// @file
/// Numbers of the text conversions: character set codes, control codes and
/// the layout of UTF-8.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio {

/// Character set codes of ETSI TS 101 756, table 1.
constexpr std::uint8_t kCharsetNibbleEbuLatin = 0x0;
constexpr std::uint8_t kCharsetNibbleUcs2 = 0x6;
constexpr std::uint8_t kCharsetNibbleUtf8 = 0xF;

/// Control codes of a DAB text (EN 300 401, 7.4.5.2): padding, preferred
/// line break, end of headline and preferred word break.
constexpr char32_t kTextPadding = 0x00;
constexpr char32_t kTextLineBreak = 0x0A;
constexpr char32_t kTextHeadlineEnd = 0x0B;
constexpr char32_t kTextWordBreak = 0x1F;

/// Characters a text is decoded into, at most; a DLS has 128 bytes.
constexpr std::size_t kMaxTextCodePoints = 128;

/// What stands for bytes that are no character.
constexpr char32_t kReplacementChar = 0xFFFD;

/// Code points that are no character (UTF-16 surrogates), and the last one.
constexpr char32_t kSurrogateFirst = 0xD800;
constexpr char32_t kSurrogateLast = 0xDFFF;
constexpr char32_t kLastCodePoint = 0x10FFFF;

/// Longest UTF-8 character.
constexpr std::size_t kUtf8MaxBytes = 4;

/// Lead byte of a UTF-8 character of 1 to 4 bytes: the bits that tell the
/// length, their value, and the lowest code point of that length.
constexpr std::array<std::uint8_t, kUtf8MaxBytes> kUtf8LeadMask = {
    0x80, 0xE0, 0xF0, 0xF8};
constexpr std::array<std::uint8_t, kUtf8MaxBytes> kUtf8LeadTag = {
    0x00, 0xC0, 0xE0, 0xF0};
constexpr std::array<char32_t, kUtf8MaxBytes> kUtf8LowestOfLength = {
    0x00, 0x80, 0x800, 0x10000};

/// Continuation byte: its tag, the bits that tell it and those it carries.
constexpr std::uint8_t kUtf8TailTag = 0x80;
constexpr std::uint8_t kUtf8TailMask = 0xC0;
constexpr std::uint8_t kUtf8TailBits = 0x3F;
constexpr unsigned kUtf8TailWidth = 6;

/// Bytes of one UCS-2 character.
constexpr std::size_t kUcs2Bytes = 2;

}  // namespace radio
