// uses-cert: stamp-file GOLD 8002-9F01-2814-446B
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
