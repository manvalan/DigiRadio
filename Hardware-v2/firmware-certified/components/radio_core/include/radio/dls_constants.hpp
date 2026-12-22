// uses-cert: stamp-file GOLD FE9C-28E5-2378-1472
/// @file
/// Layout of the DLS blocks as the chip delivers them (AN649 p.433-434,
/// ETSI EN 300 401 7.4.5.2 and ETSI TS 102 980).
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio {

/// Longest message of a dynamic label.
constexpr std::size_t kDlsMaxBytes = 128;

/// Longest dynamic label in UTF-8: three bytes a byte at worst.
constexpr std::size_t kDlsUtf8Bytes = 384;

/// The two bytes in front of every block.
constexpr std::size_t kDlsPrefixBytes = 2;

/// First byte: toggle, command flag C and command.
constexpr std::uint8_t kDlsToggleBit = 0x80;
constexpr std::uint8_t kDlsCommandFlag = 0x10;
constexpr std::uint8_t kDlsCommandMask = 0x0F;
constexpr std::uint8_t kDlsCommandRemove = 0x01;
constexpr std::uint8_t kDlsCommandPlus = 0x02;

/// Second byte: the character set of a message, the link bit of DL Plus.
constexpr unsigned kDlsCharsetShift = 4;
constexpr std::uint8_t kDlsLinkBit = 0x10;

/// First byte of a DL Plus command: CId, IT, IR and number of tags less
/// one.
constexpr unsigned kDlPlusCidShift = 4;
constexpr std::uint8_t kDlPlusTagsCid = 0;
constexpr std::uint8_t kDlPlusItemToggleBit = 0x08;
constexpr std::uint8_t kDlPlusRunningBit = 0x04;
constexpr std::uint8_t kDlPlusCountMask = 0x03;

/// Tags of one command at most, and the three seven-bit fields of each.
constexpr std::size_t kDlPlusMaxTags = 4;
constexpr std::size_t kDlPlusTagBytes = 3;
constexpr std::size_t kDlPlusTypeAt = 0;
constexpr std::size_t kDlPlusStartAt = 1;
constexpr std::size_t kDlPlusLengthAt = 2;
constexpr std::uint8_t kDlPlusFieldMask = 0x7F;

/// Content types the radio shows (TS 102 980, table A.1).
constexpr std::uint8_t kDlPlusItemTitle = 1;
constexpr std::uint8_t kDlPlusItemArtist = 4;

/// The character a delete object points at.
constexpr char32_t kDlPlusBlank = 0x20;

}  // namespace radio
