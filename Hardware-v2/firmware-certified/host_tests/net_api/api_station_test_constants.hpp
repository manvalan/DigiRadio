// uses-cert: stamp-file GOLD 6673-DEAC-4DE6-04F2
/// @file
/// Numbers of the station tests of net_api.
#pragma once

#include <cstdint>

namespace api_test {

/// Station of the legacy round-trip test.
constexpr std::uint32_t kJazzKhz = 101500;
constexpr int kJazzSlot = 3;

/// DAB station of the legacy parse test.
constexpr std::uint8_t kBbcIndex = 12;
constexpr std::uint32_t kBbcService = 42;
constexpr std::uint32_t kBbcComponent = 1;

}  // namespace api_test
