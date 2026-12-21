// uses-cert: stamp-file GOLD 1C45-20AA-A65B-6BA3
/// @file
/// Numbers of the FM side of the Si4684 (Silicon Labs AN649).
#pragma once

#include <cstdint>

namespace radio {

/// Lowest and highest frequency of the FM band, in kHz.
constexpr std::uint32_t kFmBandBottomKhz = 87500;
constexpr std::uint32_t kFmBandTopKhz = 108000;

/// Spacing of the channels, in kHz. Both band limits are on this grid.
constexpr std::uint32_t kFmStepKhz = 100;

/// Unit of the frequency fields of the chip, in kHz.
constexpr std::uint32_t kFmChipUnitKhz = 10;

}  // namespace radio
