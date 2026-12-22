// uses-cert: stamp-file GOLD 85A9-452C-8329-DF7D
/// @file
/// Words and levels of the meter tests. Values only.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace dsp::meter_test {

/// 1.0 in 8.24.
constexpr std::int32_t kFullScale = 1 << 24;
constexpr std::int32_t kHalfScale = 1 << 23;
constexpr std::int32_t kTenthScale = 1677722;
/// 20 log10(0.5) = -6.02 dB.
constexpr core::Level<core::ddBFS> kHalfScaleLevel{-60};
constexpr core::Level<core::ddBFS> kTenthScaleLevel{-200};
constexpr core::Level<core::ddBFS> kFloorLevel{-1200};
/// -128.0 in 8.24: 20 log10(128) = 42.1 dB.
constexpr core::Level<core::ddBFS> kWordLimitLevel{421};

}  // namespace dsp::meter_test
