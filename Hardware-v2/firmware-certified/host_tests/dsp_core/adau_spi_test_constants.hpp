// uses-cert: stamp-file GOLD AF44-B8D9-13F5-FE12
/// @file
/// Expected settings of the ADAU1452 port. This file holds values only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace dsp_test {

/// Clock the legacy firmware used.
constexpr std::int32_t kLegacyClockHz = 10000000;
/// Header and one largest block.
constexpr std::size_t kLongestFrame = 4083;

}  // namespace dsp_test
