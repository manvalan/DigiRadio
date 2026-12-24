// uses-cert: stamp-file GOLD EABF-D37A-66D9-2B52
/// @file
/// Constants of the tests of the program file kept on U3.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace dsp::test {

/// The layout the specification gives, written out again on purpose.
constexpr std::array<std::uint8_t, 4> kFileMagic = {'A', 'D', 'P', 'F'};
constexpr std::size_t kFileVersionAt = 4;
constexpr std::size_t kFileLengthAt = 5;
constexpr std::size_t kFileCrcAt = 9;
constexpr std::size_t kFileIdentityAt = 13;
constexpr std::size_t kFileHeaderSize = 45;
constexpr std::size_t kFileNumberSize = 4;
constexpr std::size_t kFileIdentitySize = 32;

/// A format version nobody writes.
constexpr std::uint8_t kUnknownFileVersion = 9;

/// Bit flipped to corrupt one byte.
constexpr std::uint8_t kFlippedBit = 0x10;

/// Byte that fills a made-up image.
constexpr std::uint8_t kFillerByte = 0x5A;

/// Largest image a file may hold.
constexpr std::size_t kLargestImage = 131072;

/// A digest of another program.
constexpr std::string_view kOtherDigest =
    "00112233445566778899aabbccddeeff00112233445566778899aabbccddeeff";

/// First and last bytes of kOtherDigest.
constexpr std::uint8_t kOtherSecondByte = 0x11;
constexpr std::size_t kOtherSecondAt = 1;
constexpr std::uint8_t kOtherLastByte = 0xFF;

/// Texts that are not a digest.
constexpr std::string_view kShortDigest = "0011";
constexpr std::string_view kNotHexDigest =
    "g0112233445566778899aabbccddeeff00112233445566778899aabbccddeeff";
constexpr std::string_view kNotHexLowDigest =
    "0g112233445566778899aabbccddeeff00112233445566778899aabbccddeeff";

}  // namespace dsp::test
