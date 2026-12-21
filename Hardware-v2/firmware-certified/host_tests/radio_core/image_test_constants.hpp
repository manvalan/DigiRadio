// uses-cert: stamp-file GOLD 67E7-9AB4-8E75-5C65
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

/// Store header written by the legacy serializeBlobStoreHeader() for three
/// synthetic images of 100, 5000 and 10 bytes, byte k of image i being
/// (7 k + i) mod 256.
constexpr std::array<std::uint8_t, 64> kLegacyHeader = {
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
constexpr std::array<std::uint32_t, 3> kImageSizes = {100, 5000, 10};
constexpr std::array<std::uint32_t, 3> kImageCrcs = {
    0x821D3E85, 0xA9B24858, 0x4D58BAD4};

/// Value of every byte of erased flash.
constexpr std::uint8_t kErasedByte = 0xFF;

/// A format version the code does not read.
constexpr std::uint32_t kUnknownVersion = 2;

}  // namespace radio_test
