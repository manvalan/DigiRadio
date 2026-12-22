// uses-cert: stamp-file GOLD 7F09-F3ED-1873-70BD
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
