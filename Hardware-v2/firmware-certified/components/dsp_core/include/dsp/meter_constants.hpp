// uses-cert: stamp-file GOLD 5840-4EB8-D0E9-FA3B
/// @file
/// Scale of the level meters of DSP program v5. Values only: no function
/// lives here.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace dsp {

/// The word of a meter at 0 dBFS: 1.0 in 8.24.
constexpr std::int32_t kMeterFullScaleWord = 1 << 24;
/// Lowest level told apart from silence.
constexpr core::Level<core::ddBFS> kMeterFloor{-1200};
/// Tenths of a dB per decade of amplitude.
constexpr double kDeciDecibelsPerDecade = 200;

}  // namespace dsp

namespace dsp {

/// Fewest and most reads of one measure.
// uses-cert: stamp GOLD 52FA-910B-F668-32EB
struct MeterReadsRange {
    /// One read.
    static constexpr std::uint8_t kMin = 1;
    /// Bounds the time a measure holds the DSP task.
    static constexpr std::uint8_t kMax = 32;
};

}  // namespace dsp
