// uses-cert: stamp-file GOLD F332-BCBB-D25D-A40B
/// @file
/// Values that the power rail tests use. The tests name every number here,
/// so that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstdint>
#include <limits>

namespace platform_test {

/// Clock reading, in milliseconds, at which the tests power the rail.
constexpr std::uint32_t kPowerOnMs = 5000;
/// Settle time that the tests expect the constants header to give.
constexpr std::uint32_t kExpectedSettleMs = 100;
/// A second, later clock reading for a repeated enable.
constexpr std::uint32_t kLaterEnableMs = 5080;
/// Clock reading close to the wrap of the 32-bit millisecond counter.
constexpr std::uint32_t kNearWrapMs =
    std::numeric_limits<std::uint32_t>::max() - 1;
/// Half the clock range, from which a reading counts as before power-on.
constexpr std::uint32_t kExpectedHalfRangeMs = 0x80000000U;
/// A little more than a whole turn of the clock, as the counter shows it.
constexpr std::uint32_t kPastWrapMs = 5;
/// Readings the concurrent reader makes.
constexpr std::uint32_t kConcurrentPolls = 20000;
/// Power cycles the concurrent writer makes.
constexpr std::uint32_t kConcurrentCycles = 500;

}  // namespace platform_test
