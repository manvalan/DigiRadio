// uses-cert: stamp-file GOLD 0CC1-10DF-BF61-989F
/// @file
/// Values the BT1058 tests use.
#pragma once

#include <cstdint>

namespace bt1058_test {

/// A2DP state "streaming" of the module.
constexpr std::uint32_t kStreamingState = 4;

/// A2DP state "connected" of the module.
constexpr std::uint32_t kConnectedState = 3;

/// Time at which the sequencer tests start, in ms.
constexpr std::uint32_t kStartMs = 1000;

/// Distance from the largest 32-bit time at which the wrap test starts.
constexpr std::uint32_t kWrapMarginMs = 50;

/// A number above every A2DP state of the module.
constexpr std::uint32_t kBeyondA2dpState = 6;

}  // namespace bt1058_test
