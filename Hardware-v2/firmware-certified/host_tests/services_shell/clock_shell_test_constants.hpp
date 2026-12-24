// uses-cert: stamp-file GOLD 761A-8A90-89E5-014D
/// @file
/// Values used by the tests of the shell of the clock.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "boot/health_group_constants.hpp"

namespace svc_shell_test {

/// Wednesday 2026-12-23 12:00:00 UTC.
constexpr std::int64_t kWednesdayNoonUtc = 1798027200;

/// The instant the monotonic clock of the tests shows.
constexpr std::int64_t kReadAtMs = 5000;

/// 2099-12-31 23:59:59 UTC, the last second the radio accepts.
constexpr std::int64_t kLastUtcSecond = 4102444799;

/// The member of the part "clock" ahead of its value: quoted name and colon.
constexpr std::string_view kClockMember = R"("clock":)";

/// Bytes the value of the part may take: its boot quota less that member.
constexpr std::size_t kClockPartValueBytes =
    boot::kClockPartBytes - kClockMember.size();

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
