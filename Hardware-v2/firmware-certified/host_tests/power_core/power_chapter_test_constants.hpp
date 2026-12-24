// uses-cert: stamp-file GOLD 8E91-A929-9660-0E76
/// @file
/// Values of the alert, monitor, OTA guard and boot tests. Every number of
/// those tests has a name here.
#pragma once

#include <chrono>
#include <cstdint>
#include <limits>

#include "../instant_at.hpp"

namespace power_test {

/// Clock reading of the first sample.
constexpr std::uint32_t kStartMs = 5000;
/// The same reading, as the analog gate takes it.
constexpr auto kStart =
    test_time::at(core::Delay<core::ms>{kStartMs});
/// Debounce time that the tests expect.
constexpr std::uint32_t kExpectedDebounceMs = 20;
/// Poll period that the tests expect.
constexpr std::uint32_t kExpectedPollMs = 1000;
/// Clock reading of the third round of readings.
constexpr std::uint32_t kThirdRoundMs = 7000;
/// Clock reading of the fourth one.
constexpr std::uint32_t kFourthRoundMs = 8000;
/// Clock reading close to the wrap of the 32-bit millisecond counter.
constexpr std::uint32_t kBeforeWrapMs =
    std::numeric_limits<std::uint32_t>::max() - 1;

/// Time a second task is given to slip inside a gate command.
constexpr std::chrono::milliseconds kSlipWindow{50};
/// Longest wait for a step that must happen; only a safety net.
constexpr std::chrono::seconds kSafetyTimeout{10};


/// Rounds written and read by the two tasks of the status cell test.
constexpr int kConcurrentRounds = 2000;

}  // namespace power_test
