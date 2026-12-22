// uses-cert: stamp-file GOLD E1F6-B789-7C3B-F696
/// @file
/// Values of the compact status tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>

#include "core/quantity.hpp"

namespace ble_maint_test {

/// Uptime of the example report, in milliseconds.
constexpr core::Delay<core::ms> kExampleUptime{61999};

/// Signal of the example node, in dBm.
constexpr std::int8_t kExampleRssiDbm = -57;

/// Most negative signal a node can report.
constexpr std::int8_t kWorstRssiDbm = std::numeric_limits<std::int8_t>::min();

/// Longest uptime the clock can count.
constexpr core::Delay<core::ms> kLongestUptime{
    std::numeric_limits<std::int64_t>::max()};

/// Largest slot index and counter.
constexpr std::uint32_t kLargestNumber =
    std::numeric_limits<std::uint32_t>::max();

/// Largest slot index.
constexpr std::uint8_t kLargestSlot = std::numeric_limits<std::uint8_t>::max();

/// Length of a firmware text far longer than the status shows.
constexpr std::size_t kHugeFirmwareChars = 4096;

/// A value outside every enumeration of the status.
constexpr std::uint8_t kOutOfRangeValue = 200;

}  // namespace ble_maint_test
