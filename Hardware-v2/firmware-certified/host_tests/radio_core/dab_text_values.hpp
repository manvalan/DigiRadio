// uses-cert: stamp-file GOLD D37A-F732-91B4-B941
/// @file
/// Bytes and code points of the DAB text tests.
#pragma once

#include <array>
#include <cstddef>

#include "dab_text_test_constants.hpp"

namespace radio_test {

/// "Citt" followed by the EBU Latin a grave (0x81).
constexpr auto kEbuCity = bytesOf(0x43, 0x69, 0x74, 0x74, 0x81);

/// EBU Latin bytes that differ from ASCII: 0x24, 0x8F, 0xA9.
constexpr auto kEbuOddOnes = bytesOf(0x24, 0x8F, 0xA9);

/// "a", line break, "b", word break, "c", headline end, padding.
constexpr auto kEbuControls =
    bytesOf(0x61, 0x0A, 0x62, 0x1F, 0x63, 0x0B, 0x00);

/// "A", e acute and the euro sign in UCS-2 big endian, one byte left.
constexpr auto kUcs2Text = bytesOf(0x00, 0x41, 0x00, 0xE9, 0x20, 0xAC, 0x00);

/// A lone UTF-16 surrogate.
constexpr auto kUcs2Surrogate = bytesOf(0xD8, 0x00);

/// "e" acute, the euro sign and a four byte character in UTF-8.
constexpr auto kUtf8Text =
    bytesOf(0xC3, 0xA9, 0xE2, 0x82, 0xAC, 0xF0, 0x9F, 0x8E, 0xB5);

/// A lone tail, a cut character, an overlong slash, a surrogate, a value
/// past the last code point and a lead that no character has.
constexpr auto kUtf8Tail = bytesOf(0x80);
constexpr auto kUtf8Cut = bytesOf(0xE2, 0x82);
constexpr auto kUtf8Overlong = bytesOf(0xC0, 0xAF);
constexpr auto kUtf8Surrogate = bytesOf(0xED, 0xA0, 0x80);
constexpr auto kUtf8PastLast = bytesOf(0xF4, 0x90, 0x80, 0x80);
constexpr auto kUtf8NoLead = bytesOf(0xFF);
constexpr auto kUtf8BadTail = bytesOf(0xC3, 0x41);

/// Character set codes: the three of the standard and two reserved ones.
constexpr unsigned kNibbleEbu = 0x0;
constexpr unsigned kNibbleUcs2 = 0x6;
constexpr unsigned kNibbleUtf8 = 0xF;
constexpr unsigned kNibbleIsoLatin = 0x4;
constexpr unsigned kNibbleReserved = 0x1;

/// Capacity that cuts inside the second e acute.
constexpr std::size_t kThreeBytes = 3;

/// Room for every EBU Latin byte of a block of them.
constexpr std::size_t kBlockBytes = 384;

/// Values of a byte.
constexpr std::size_t kByteValues = 256;

/// Bytes of one DLS.
constexpr std::size_t kBlockLength = 128;

}  // namespace radio_test
