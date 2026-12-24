// uses-cert: stamp-file GOLD 9171-0F46-35AA-029F
/// @file
/// Synthetic data of the image store host tests. No byte comes from a real
/// Si4684 firmware image.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// The nine characters of the standard CRC-32 check and their CRC.
constexpr std::array<std::uint8_t, 9> kCheckInput = {
    '1', '2', '3', '4', '5', '6', '7', '8', '9'};
constexpr std::uint32_t kCheckCrc = 0xCBF43926;

/// Size of the first piece when the check input is fed in two pieces.
constexpr std::size_t kCheckSplit = 4;

/// Store header in the format of the legacy serializeBlobStoreHeader() for
/// three synthetic images of 100, 5000 and 12 bytes, byte k of image i being
/// (7 k + i) mod 256.
constexpr std::array<std::uint8_t, 64> kLegacyHeader = {
    0x44, 0x52, 0x53, 0x49, 0x34, 0x36, 0x38, 0x34,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00,
    0x64, 0x00, 0x00, 0x00, 0x85, 0x3E, 0x1D, 0x82,
    0x00, 0x20, 0x00, 0x00, 0x88, 0x13, 0x00, 0x00,
    0x58, 0x48, 0xB2, 0xA9, 0x00, 0x40, 0x00, 0x00,
    0x0C, 0x00, 0x00, 0x00, 0x22, 0x9C, 0xFA, 0x51,
    0xD8, 0xAD, 0x25, 0x4F, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/// The same header as the legacy function wrote it for a third image of 10
/// bytes, which is not a whole number of words.
constexpr std::array<std::uint8_t, 64> kUnalignedSizeHeader = {
    0x44, 0x52, 0x53, 0x49, 0x34, 0x36, 0x38, 0x34,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00,
    0x64, 0x00, 0x00, 0x00, 0x85, 0x3E, 0x1D, 0x82,
    0x00, 0x20, 0x00, 0x00, 0x88, 0x13, 0x00, 0x00,
    0x58, 0x48, 0xB2, 0xA9, 0x00, 0x40, 0x00, 0x00,
    0x0A, 0x00, 0x00, 0x00, 0xD4, 0xBA, 0x58, 0x4D,
    0x52, 0x55, 0xB7, 0x9E, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/// What kLegacyHeader says about the three images.
constexpr std::array<std::uint32_t, 3> kImageOffsets = {4096, 8192, 16384};
constexpr std::array<std::uint32_t, 3> kImageSizes = {100, 5000, 12};
constexpr std::array<std::uint32_t, 3> kImageCrcs = {
    0x821D3E85, 0xA9B24858, 0x51FA9C22};

/// Value of every byte of erased flash.
constexpr std::uint8_t kErasedByte = 0xFF;

/// A format version the code does not read.
constexpr std::uint32_t kUnknownVersion = 2;

/// Offsets that an entry must not have: inside the header sector, not on a
/// sector boundary, past the end of the store.
constexpr std::uint32_t kOffsetInHeader = 0;
constexpr std::uint32_t kUnalignedOffset = 8193;
constexpr std::uint32_t kOffsetPastStore = 0x200000;

/// Sizes that an entry must not have: none, one byte more than what is left
/// of the store after 8192, and one that would wrap a 32-bit sum.
constexpr std::uint32_t kNoSize = 0;
constexpr std::uint32_t kSizePastStore = 0x200000 - 8192 + 1;
constexpr std::uint32_t kWrappingSize = 0xFFFFFFFF;

/// A size of the first image that runs into the second one.
constexpr std::uint32_t kOverlappingSize = 4097;

/// Step of the synthetic pattern: byte k of image i is (7 k + i) mod 256.
constexpr std::size_t kPatternStep = 7;

/// Bytes of the fake flash: up to the end of the last image.
constexpr std::size_t kFakeStoreBytes = 16384 + 12;

/// A read window, and a position in the first image that leaves fewer bytes
/// than the window before its end.
constexpr std::size_t kWindow = 16;
constexpr std::size_t kNearEnd = 90;
constexpr std::size_t kLeftAtNearEnd = 10;

/// A position in the middle of the second image: 8192 + 2500.
constexpr std::size_t kMidSecondImage = 10692;

}  // namespace radio_test
