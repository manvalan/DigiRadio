// uses-cert: stamp-file GOLD E4E7-D8C3-BFE1-1C51
/// @file
/// Expected values of the EQ host tests.
#pragma once

#include <array>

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

}  // namespace dsp::test
