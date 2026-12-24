// uses-cert: stamp-file GOLD 6488-9CB3-1CD8-471A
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
