// uses-cert: stamp-file GOLD 13F8-E910-2DF8-5197
/// @file
/// Values of the tests of the battery management members.
#pragma once

#include <cstdint>

#include "core/point.hpp"

namespace api_test {

/// STATUS with the low-voltage and the 1 % change alerts.
constexpr std::uint16_t kTwoAlertsStatus = 0x2400;
/// CONFIG with the board word.
constexpr std::uint16_t kBoardConfig = 0x9716;
/// A falling rate of 20.8 %/h, in steps of 0.208 %/h.
constexpr std::int16_t kFallingSteps = -100;
/// From 101.5 % down to the 3 % cut at 20.8 %/h, rounded down.
constexpr char kToEmptyText[] = R"("time_to_empty_s":17048,)";
/// A charger that wrote its configuration again three times.
constexpr std::uint32_t kThreeRewrites = 3;
/// A hot die, above the hot stop.
constexpr core::Temperature<core::degC> kHotDie{
    core::TemperatureInterval<core::degC>{66}};

/// An input current limit the reading carries, in milliamperes.
constexpr std::int32_t kInputCeilingMa = 1450;

/// A calibration word of +10.0 degrees, the plausible limit.
constexpr std::uint32_t kDieCalTenDegrees = 100;
/// The same field with every bit above it set, as word 4 of BLK2 may be.
constexpr std::uint32_t kDieCalTenDegreesHighBits = 0xFFFFFC64;

/// A calibration word of 51.1 degrees, beyond the plausible limit.
constexpr std::uint32_t kDieCalBeyondTheLimit = 511;

/// kHotDie less ten degrees, in tenths.
constexpr std::int32_t kHotDieLessTenDegreesDc = 560;

}  // namespace api_test
