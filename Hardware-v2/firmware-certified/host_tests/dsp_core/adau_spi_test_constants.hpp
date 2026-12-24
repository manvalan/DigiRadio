// uses-cert: stamp-file GOLD F6CF-ED9F-AF75-B5F6
/// @file
/// Expected settings of the ADAU1452 port. This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp_test {

/// Clock below the 3.072 MHz the datasheet allows before the PLL locks.
constexpr std::int32_t kPrePllClockHz = 2500000;
/// Header and one largest block.
constexpr std::size_t kLongestFrame = 4083;

}  // namespace dsp_test
