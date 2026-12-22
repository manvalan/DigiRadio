// uses-cert: stamp-file GOLD E402-1357-A00D-D8F3
/// @file
/// Values that the property tests expect, written by hand.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Sample rate the bus runs at and one it does not.
constexpr std::uint32_t kGoodRateHz = 48000;
constexpr std::uint32_t kOtherRateHz = 44100;

/// Seek limits that are accepted, in kHz.
constexpr std::uint32_t kSeekLowKhz = 87500;
constexpr std::uint32_t kSeekHighKhz = 108000;

/// Limits below the band, above it and off the 10 kHz grid.
constexpr std::array<std::uint32_t, 3> kBadSeekKhz = {87400, 108100, 87505};

/// A spacing of the chip and one it does not have.
constexpr std::uint32_t kGoodSpacingKhz = 50;
constexpr std::uint32_t kBadSpacingKhz = 150;

}  // namespace radio_test
