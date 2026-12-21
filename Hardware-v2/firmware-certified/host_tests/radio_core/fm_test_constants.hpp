// uses-cert: stamp-file GOLD FFA1-9F90-EF40-77D7
/// @file
/// Values that the FM host tests expect, worked out from the datasheet
/// (AN649) and the legacy driver, not from the code under test.
#pragma once

#include <cstdint>

namespace radio_test {

/// Band edges and middle, in kHz and in the 10 kHz units of the chip.
constexpr std::uint32_t kLowKhz = 87500;
constexpr std::uint32_t kMidKhz = 100000;
constexpr std::uint32_t kHighKhz = 108000;
constexpr std::uint16_t kMidChipUnits = 10000;

/// Outside the band, one channel away from each edge.
constexpr std::uint32_t kBelowBandKhz = 87400;
constexpr std::uint32_t kAboveBandKhz = 108100;

/// Inside the band but between two channels.
constexpr std::uint32_t kOffGridKhz = 100050;

}  // namespace radio_test
