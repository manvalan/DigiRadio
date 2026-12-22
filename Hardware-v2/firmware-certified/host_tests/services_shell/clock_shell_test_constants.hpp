// uses-cert: stamp-file GOLD FC3B-E058-AB71-10B4
/// @file
/// Values used by the tests of the shell of the clock.
#pragma once

#include <cstddef>
#include <cstdint>

namespace svc_shell_test {

/// Wednesday 2026-12-23 12:00:00 UTC.
constexpr std::int64_t kWednesdayNoonUtc = 1798027200;

/// The instant the monotonic clock of the tests shows.
constexpr std::int64_t kReadAtMs = 5000;

/// 2099-12-31 23:59:59 UTC, the last second the radio accepts.
constexpr std::int64_t kLastUtcSecond = 4102444799;

/// Bytes the value of the part "clock" may take: its share of 70 bytes less
/// the quoted name and the colon.
constexpr std::size_t kClockPartValueBytes = 62;

/// An age and a count of invalid times beyond what the card shows.
constexpr std::int64_t kHugeAgeSeconds = 100000000;
constexpr int kManyInvalidTimes = 1000;

/// The age of the example of the card.
constexpr std::int64_t kShownAgeSeconds = 12;

/// The lengths around the longest DNS name.
constexpr std::size_t kLongestDnsName = 253;
constexpr std::size_t kTooLongDnsName = 254;

/// Rounds of the concurrency tests.
constexpr int kConcurrentRounds = 2000;

}  // namespace svc_shell_test
