// uses-cert: stamp-file GOLD 0CA4-0826-A926-5660
/// @file
/// Values of the tests of the curve port.
#pragma once

#include <cstdint>

namespace radio_api_test {

/// The line of the peaks at 40 on 6D and at 60 on 12A, worked out by hand
/// in curve_test_constants.hpp: VARM 543, VARB -62.
constexpr std::int16_t kPeaksSlope = 543;
constexpr std::int16_t kPeaksIntercept = -62;

/// The DAB factory line of the board.
constexpr std::int16_t kFactorySlope = -1879;
constexpr std::int16_t kFactoryIntercept = 454;

/// A point of a curve under way: 6D at 13, 40 dBuV and a half.
constexpr std::uint16_t kRunningCap = 13;
constexpr std::int16_t kRunningQ8 = 10368;
constexpr double kRunningDbuv = 40.5;
constexpr std::int64_t kRunningShare = 25;

}  // namespace radio_api_test
