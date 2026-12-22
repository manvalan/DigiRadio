// uses-cert: stamp-file GOLD FE6B-7DE7-9F43-EF81
/// @file
/// Sample values of the sound and DSP contract tests.
#pragma once

#include "api/level_meters.hpp"

namespace api_test {

/// Levels that show every case of the number format.
constexpr api::FullScaleLevel kLoud{-6};
constexpr api::FullScaleLevel kFullScale{0};
constexpr api::FullScaleLevel kSilent{-120};
constexpr api::FullScaleLevel kHalf{-0.5};
constexpr api::FullScaleLevel kQuarterStep{-18.25};
constexpr api::FullScaleLevel kLong{-12.345678};

}  // namespace api_test
