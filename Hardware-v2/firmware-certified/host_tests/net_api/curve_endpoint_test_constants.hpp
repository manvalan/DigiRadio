// uses-cert: stamp-file GOLD 1AE4-23DC-5CCF-F3F6
/// @file
/// Values of the tests of the antenna curve routes.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

#include "api/curve_views.hpp"

namespace api_test {

/// The DAB factory line (AN851 p. 17 codes of the board).
constexpr api::VaractorCodesView kFactoryLine{-1879, 454};
/// A line saved in the NVS.
constexpr api::VaractorCodesView kSavedLine{-1500, 380};

/// A point of the answer.
constexpr std::uint8_t kPointCap = 13;
constexpr double kPointRssi = 41.5;
constexpr std::int64_t kHalfDone = 50;
constexpr std::int64_t kAllDone = 100;

/// The best of a channel of the proposal.
constexpr std::uint8_t kBestCap = 12;

/// The worst case of the answer: every channel a curve may have, every
/// capacitor from 1 to 128 by 4, the widest numbers.
constexpr std::size_t kWorstChannels = 6;
constexpr std::size_t kWorstPointsPerChannel = 32;
constexpr std::uint8_t kWidestCap = 128;
constexpr double kWidestRssi = -127.99;
constexpr std::int16_t kWidestCode = std::numeric_limits<std::int16_t>::min();

}  // namespace api_test
