// uses-cert: stamp-file GOLD C208-4298-1314-3FA1
/// @file
/// Values that the storage identity tests use. The tests name every number
/// here, so that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"

namespace storage_test {

/// Answer of a GD25Q128.
constexpr std::array<std::uint8_t, 3> kGd25q128Answer{0xC8, 0x40, 0x18};
/// Answer of a W25Q16JW.
constexpr std::array<std::uint8_t, 3> kW25q16jwAnswer{0xEF, 0x60, 0x15};
/// Answer of a W25Q128JV.
constexpr std::array<std::uint8_t, 3> kW25q128jvAnswer{0xEF, 0x40, 0x18};
/// Answer with every bit high.
constexpr std::array<std::uint8_t, 3> kHighAnswer{0xFF, 0xFF, 0xFF};
/// Answer with every bit low.
constexpr std::array<std::uint8_t, 3> kLowAnswer{0x00, 0x00, 0x00};
/// Answer of a part that the boards do not carry.
constexpr std::array<std::uint8_t, 3> kStrangerAnswer{0xC2, 0x20, 0x18};

/// Answer of the -IM variant of W25Q16JW, which the boards do not carry.
constexpr std::array<std::uint8_t, 3> kW25q16jwImAnswer{0xEF, 0x70, 0x15};
/// Parts in the table of known IDs.
constexpr std::size_t kKnownPartCount = 3;

/// Size of a 128 Mbit part.
constexpr core::Size<core::bytes> kSize16Mib{16777216};
/// Size of a 16 Mbit part.
constexpr core::Size<core::bytes> kSize2Mib{2097152};

/// An EUI-64 as a 24AA025E64 could hold it.
constexpr std::array<std::uint8_t, 8> kEui{
    0x00, 0x04, 0xA3, 0x12, 0x34, 0x56, 0x78, 0x9A};
/// Its text.
constexpr char kEuiText[] = "00:04:a3:12:34:56:78:9a";
/// An erased EEPROM.
constexpr std::array<std::uint8_t, 8> kEuiHigh{
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
/// A line held low.
constexpr std::array<std::uint8_t, 8> kEuiLow{};
/// All FF but the last byte.
constexpr std::array<std::uint8_t, 8> kEuiAlmostHigh{
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFE};
/// All 00 but the last byte.
constexpr std::array<std::uint8_t, 8> kEuiAlmostLow{0, 0, 0, 0, 0, 0, 0, 1};

}  // namespace storage_test
