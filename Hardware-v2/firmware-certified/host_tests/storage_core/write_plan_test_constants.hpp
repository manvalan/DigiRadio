// uses-cert: stamp-file GOLD A7A1-0323-7474-CCD3
/// @file
/// Small geometry and byte patterns of the write plan tests.
#pragma once

#include <cstddef>
#include <cstdint>

namespace storage_test {

/// Sector size of the tests.
inline constexpr std::uint32_t kSectorBytes = 8;
/// Page size of the tests.
inline constexpr std::uint32_t kPageBytes = 4;
/// A page size that does not divide the test sector.
inline constexpr std::uint32_t kUnevenPageBytes = 3;

/// Two whole sectors.
inline constexpr std::size_t kTwoSectorsBytes = 16;
/// One whole sector and five bytes: the last page holds one byte.
inline constexpr std::size_t kPartialBytes = 13;

/// First byte of the second page.
inline constexpr std::size_t kSecondPageByte = 4;
/// First byte of the second sector.
inline constexpr std::size_t kSecondSectorByte = 8;
/// First byte of the fourth page.
inline constexpr std::size_t kFourthPageByte = 12;

/// Index of the third page.
inline constexpr std::uint32_t kThirdPage = 2;
/// Index of the fourth page.
inline constexpr std::uint32_t kFourthPage = 3;

/// A programmed byte.
inline constexpr std::uint8_t kData = 0x5A;
/// kData with more bits cleared: reachable by programming.
inline constexpr std::uint8_t kLessBits = 0x50;
/// kData with one more bit set: needs an erase.
inline constexpr std::uint8_t kMoreBits = 0x5B;

}  // namespace storage_test
