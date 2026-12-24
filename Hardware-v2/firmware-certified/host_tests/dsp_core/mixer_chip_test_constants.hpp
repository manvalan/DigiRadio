// uses-cert: stamp-file GOLD CEEF-8DAC-7179-0D33
/// @file
/// Cells and words of the mixer state the chip holds.
#pragma once

#include <cstdint>

namespace dsp::test {

/// 8.24 words of a trim and the dB they stand for.
constexpr std::int32_t kHalfWord = 0x00800000;
constexpr double kHalfWordDb = -6.02;
constexpr std::int32_t kEightTimesWord = 0x08000000;
constexpr double kHighestTrimDb = 12.0;
constexpr double kLowestTrimDb = -24.0;

}  // namespace dsp::test
