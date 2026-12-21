// uses-cert: stamp-file GOLD 711B-187D-E25C-B116
/// @file
/// Values of the store state and command size tests.
#pragma once

#include <cstddef>

namespace radio_test {

/// Bytes of the longest command: POWER_UP.
constexpr std::size_t kLongestCommandBytes = 16;

}  // namespace radio_test
