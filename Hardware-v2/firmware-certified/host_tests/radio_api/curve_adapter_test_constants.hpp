// uses-cert: stamp-file GOLD 14C9-B21A-B8CC-9662
/// @file
/// Values of the tests of the curve port.
#pragma once

#include <cstdint>

namespace radio_api_test {

/// The line of the peaks at 40 on 6D and at 60 on 12A, worked out by hand
/// in curve_test_constants.hpp: VARM 543, VARB -62.
constexpr std::int16_t kPeaksSlope = 543;
constexpr std::int16_t kPeaksIntercept = -62;

/// The DAB factory line of the board: the curve of board 1 on 29/12.
constexpr std::int16_t kFactorySlope = -653;
constexpr std::int16_t kFactoryIntercept = 160;

/// A point of a curve under way: 6D at 13, 40 dBuV and a half.
constexpr std::uint16_t kRunningCap = 13;
constexpr std::int16_t kRunningQ8 = 10368;
constexpr double kRunningDbuv = 40.5;
constexpr std::int64_t kRunningShare = 25;

}  // namespace radio_api_test
