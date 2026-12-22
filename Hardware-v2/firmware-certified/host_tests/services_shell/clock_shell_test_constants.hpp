// uses-cert: stamp-file GOLD ABA3-78A6-D721-7DB9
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

/// Rounds of the concurrency tests.
constexpr int kConcurrentRounds = 2000;

}  // namespace svc_shell_test
