// uses-cert: stamp-file GOLD A718-079C-C0BA-8875
/// @file
/// Values the BT1058 tests use.
#pragma once

#include <cstdint>

namespace bt1058_test {

/// A2DP state "streaming" of the module.
constexpr std::uint32_t kStreamingState = 4;

/// Time at which the sequencer tests start, in ms.
constexpr std::uint32_t kStartMs = 1000;

/// Distance from the largest 32-bit time at which the wrap test starts.
constexpr std::uint32_t kWrapMarginMs = 50;

}  // namespace bt1058_test
