// uses-cert: stamp-file GOLD 3859-64F7-F9F7-61D9
/// @file
/// Expected values of the EQ host tests.
#pragma once

#include <array>
#include <cstddef>

#include "dsp/biquad.hpp"
#include "dsp_test_constants.hpp"

namespace dsp::test {

/// Filters on or outside the stability triangle |a2| < 1, |a1| < 1 - a2
/// (signs of the program), and filters one LSB inside it.
constexpr auto kUnstableFilters = std::to_array<dsp::Biquad>({
    {1, 0, 0, 0, 1.0},     {1, 0, 0, 0, -1.0},   {1, 0, 0, 0, -1.5},
    {1, 0, 0, 1.5, -0.5},  {1, 0, 0, -1.5, -0.5}, {1, 0, 0, 0.5, 0.5},
});
constexpr auto kBarelyStableFilters = std::to_array<dsp::Biquad>({
    {1, 0, 0, 0, 1.0 - kOneLsb},
    {1, 0, 0, 0, kOneLsb - 1.0},
    {1, 0, 0, 1.5 - kOneLsb, -0.5},
    {1, 0, 0, kOneLsb - 1.5, -0.5},
});

/// The first two stages the app's profile can change.
constexpr std::size_t kFirstProfileStage = 1;
constexpr std::size_t kSecondProfileStage = 2;

/// A bus call inside the second stage: one stage takes seven writes and five
/// reads.
constexpr std::size_t kCallInSecondStage = 14;

/// The first of the bands the app's profile does not show.
constexpr std::size_t kFirstFreeBandStage = 6;

}  // namespace dsp::test
