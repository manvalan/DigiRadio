// uses-cert: stamp-file GOLD C315-777A-F395-53F7
/// @file
/// Sample values of the sound and DSP contract tests.
#pragma once

#include "api/level_meters.hpp"
#include "dsp/adau_address.hpp"

namespace api_test {

/// Address of the sample cell.
constexpr dsp::AdauAddress kCellAddress{24576};

/// Value of the sample write.
constexpr double kHalfGain = 0.5;

/// Levels that show every case of the number format.
constexpr api::FullScaleLevel kLoud{-6};
constexpr api::FullScaleLevel kFullScale{0};
constexpr api::FullScaleLevel kSilent{-120};
constexpr api::FullScaleLevel kHalf{-0.5};
constexpr api::FullScaleLevel kQuarterStep{-18.25};
constexpr api::FullScaleLevel kLong{-12.345678};

}  // namespace api_test
