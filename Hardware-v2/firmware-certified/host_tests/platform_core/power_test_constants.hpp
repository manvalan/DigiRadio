// uses-cert: stamp-file GOLD BBCA-9B10-A947-11CA
/// @file
/// Values that the power rail tests use. The tests name every number here,
/// so that no literal other than 0, 1 and 2 appears in a test source.
#pragma once

#include <cstdint>
#include <limits>

#include "core/point.hpp"
#include "core/quantity.hpp"
#include "../instant_at.hpp"
namespace platform_test {

/// Clock reading at which the tests power the rail.
constexpr auto kPowerOn = test_time::at(core::Delay<core::ms>{5000});
/// Settle time that the tests expect the constants header to give.
constexpr core::Delay<core::ms> kExpectedSettle{100};
/// The shortest step of the clock.
constexpr core::Delay<core::ms> kOneMs{1};
/// A second, later clock reading for a repeated enable.
constexpr auto kLaterEnable = test_time::at(core::Delay<core::ms>{5080});
/// Four weeks without a query, longer than half of a 32-bit count.
constexpr core::Delay<core::ms> kFourWeeks{
    std::int64_t{28} * 24 * 60 * 60 * 1000};
/// One whole turn of a 32-bit count of milliseconds.
constexpr core::Delay<core::ms> kTurnOf32Bits{
    std::int64_t{std::numeric_limits<std::uint32_t>::max()} + 1};
/// Readings the concurrent reader makes.
constexpr std::uint32_t kConcurrentPolls = 20000;
/// Power cycles the concurrent writer makes.
constexpr std::uint32_t kConcurrentCycles = 500;

/// Power-ups by an alarm then by a person, while another task reads.
constexpr int kOriginRounds = 200;

}  // namespace platform_test
