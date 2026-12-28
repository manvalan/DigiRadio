// uses-cert: stamp-file GOLD AB79-0647-366B-9127
/// @file
/// Values of the tests of the crystal job routes.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

namespace api_test {

/// The two stations of a request, in kHz.
constexpr std::int32_t kJobStation = 98100;
constexpr std::int32_t kJobSecond = 105100;

/// A capacitor tried and its offset.
constexpr std::uint8_t kTriedCtun = 4;
constexpr std::int32_t kTriedPpm = -6;

/// The share of an ended job.
constexpr std::int32_t kJobDone = 100;

/// The worst case of the answer: every capacitor the search can try, the
/// widest numbers.
constexpr std::size_t kWorstTrials = 16;
constexpr std::uint8_t kWidestCtun = 63;
constexpr std::int32_t kWidestPpm = std::numeric_limits<std::int32_t>::min();

}  // namespace api_test
