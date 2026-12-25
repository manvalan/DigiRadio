// uses-cert: stamp-file GOLD D51D-25F9-6779-522D
/// @file
/// The file of the radio page on U3: its name, its limit and the layout of
/// the envelope that goes before the gzip page.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "api/page_source_constants.hpp"

namespace net_shell {

/// Name of the page file on the U3 volume.
constexpr std::string_view kPageFileName{"radio-page.pg"};

/// The first four bytes of every page file.
constexpr std::array<std::uint8_t, 4> kPageMagic{'D', 'R', 'P', 'G'};

/// The only layout of the envelope this firmware reads.
constexpr std::uint32_t kPageFormatVersion = 1;

/// Largest page file, envelope included, that the radio accepts.
constexpr std::size_t kPageFileLimit = 96 * 1024;

/// Bytes of the envelope: magic, format, length and CRC.
constexpr std::size_t kPageHeaderBytes = 16;

/// Where the format version starts, little-endian.
constexpr std::size_t kPageFormatOffset = 4;

/// Where the length of the gzip page starts, little-endian.
constexpr std::size_t kPageLengthOffset = 8;

/// Where the CRC-32 of the gzip page starts, little-endian.
constexpr std::size_t kPageCrcOffset = 12;

/// Hex digits of a page tag.
constexpr std::size_t kPageTagDigits = api::kPageTagChars;

/// Characters of a page tag in quotes, as an ETag.
constexpr std::size_t kQuotedTagChars = kPageTagDigits + 2;

/// Bits of one hex digit.
constexpr unsigned kHexDigitBits = 4;

/// The lowest hex digit of a number.
constexpr std::uint32_t kHexDigitMask = 0xF;

/// The hex digits, lowest value first.
constexpr std::string_view kHexDigits{"0123456789abcdef"};

}  // namespace net_shell
