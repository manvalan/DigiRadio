// uses-cert: stamp-file GOLD 0306-F1BD-4F18-E393
/// @file
/// Numbers of the DLS tests.
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Prefix of a message with toggle 0 and 1, and its EBU and UTF-8 sets.
constexpr std::uint8_t kPrefixMessage = 0x00;
constexpr std::uint8_t kPrefixMessageToggled = 0x80;
constexpr std::uint8_t kSetEbu = 0x00;
constexpr std::uint8_t kSetUtf8 = 0xF0;
constexpr std::uint8_t kSetReserved = 0x10;

/// Prefix of the removal, of DL Plus and of an unknown command.
constexpr std::uint8_t kPrefixRemove = 0x11;
constexpr std::uint8_t kPrefixPlus = 0x12;
constexpr std::uint8_t kPrefixUnknown = 0x13;

/// Second prefix byte of DL Plus: link 0 and 1.
constexpr std::uint8_t kLinkZero = 0x00;
constexpr std::uint8_t kLinkOne = 0x10;

/// First command byte: running with one tag or two, stopped, toggled item,
/// a reserved CId.
constexpr std::uint8_t kRunningOneTag = 0x04;
constexpr std::uint8_t kRunningTwoTags = 0x05;
constexpr std::uint8_t kStoppedOneTag = 0x00;
constexpr std::uint8_t kToggledItem = 0x0C;
constexpr std::uint8_t kReservedCid = 0x14;

/// Content types.
constexpr std::uint8_t kTypeDummy = 0;
constexpr std::uint8_t kTypeTitle = 1;
constexpr std::uint8_t kTypeArtist = 4;

/// "Song by Band": where the title and the artist are.
constexpr std::uint8_t kTitleStart = 0;
constexpr std::uint8_t kTitleExtra = 3;
constexpr std::uint8_t kArtistStart = 8;
constexpr std::uint8_t kArtistExtra = 3;
/// The blank after "Song".
constexpr std::uint8_t kBlankStart = 4;
/// Past the end of the message.
constexpr std::uint8_t kFarStart = 100;

/// Longest message and one byte more.
constexpr std::size_t kLongestMessage = 128;
constexpr std::size_t kTooLongMessage = 129;

/// "a", preferred line break, e acute in EBU Latin, word break, "b".
constexpr std::uint8_t kAccented[] = {0x61, 0x0A, 0x82, 0x1F, 0x62};

/// Tag of the e acute: third character, one after it.
constexpr std::uint8_t kAccentStart = 2;
constexpr std::uint8_t kAccentExtra = 2;

}  // namespace radio_test
