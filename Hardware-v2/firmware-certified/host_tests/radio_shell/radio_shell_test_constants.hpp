// uses-cert: stamp-file GOLD 1871-D5F9-7E0B-7A61
/// @file
/// Values the radio shell tests use.
#pragma once

#include <cstdint>

namespace radio_shell_test {

/// An uptime past the range of a 32-bit millisecond counter.
constexpr std::uint64_t kUptimePast32BitsMs = 5'000'000'000;

/// Microseconds that do not fill a millisecond.
constexpr std::uint64_t kPartialMilliMicros = 999;

}  // namespace radio_shell_test
