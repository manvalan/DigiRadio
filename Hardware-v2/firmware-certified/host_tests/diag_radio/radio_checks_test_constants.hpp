// uses-cert: stamp-file GOLD E253-3C9D-56FA-81FE
/// @file
/// Values of the tests of the radio checks. This file holds values only.
#pragma once

#include <cstdint>

namespace radio_checks_test {

/// Uptime of the fake clock, in ms.
inline constexpr std::uint32_t kNowMs = 4200;

/// Later uptime, in ms.
inline constexpr std::uint32_t kLaterMs = 9100;

/// Publications of the concurrency test.
inline constexpr int kRounds = 2000;

}  // namespace radio_checks_test
