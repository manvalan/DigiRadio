// uses-cert: stamp-file GOLD 42A8-45B4-A442-A342
/// @file
/// Values of the alert, monitor, OTA guard and boot tests. Every number of
/// those tests has a name here.
#pragma once

#include <chrono>
#include <cstdint>
#include <limits>

namespace power_test {

/// Clock reading of the first sample.
constexpr std::uint32_t kStartMs = 5000;
/// Debounce time that the tests expect.
constexpr std::uint32_t kExpectedDebounceMs = 20;
/// Poll period that the tests expect.
constexpr std::uint32_t kExpectedPollMs = 1000;
/// Clock reading close to the wrap of the 32-bit millisecond counter.
constexpr std::uint32_t kBeforeWrapMs =
    std::numeric_limits<std::uint32_t>::max() - 1;

/// Time a second task is given to slip inside a gate command.
constexpr std::chrono::milliseconds kSlipWindow{50};
/// Longest wait for a step that must happen; only a safety net.
constexpr std::chrono::seconds kSafetyTimeout{10};

}  // namespace power_test
