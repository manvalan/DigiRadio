// uses-cert: stamp-file GOLD 60B3-95CA-5451-FC35
/// @file
/// Words and limits of the member "clock" of the health card. They are short:
/// the whole member has 70 bytes. Each table is indexed by its enum.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace svc_shell {

/// Name of the member.
inline constexpr char kClockPartName[] = "clock";

/// Fields: state, source, age in seconds, SNTP client, invalid times.
inline constexpr char kClockStateField[] = "st";
inline constexpr char kClockSourceField[] = "src";
inline constexpr char kClockAgeField[] = "age";
inline constexpr char kClockSntpField[] = "ntp";
inline constexpr char kClockInvalidField[] = "bad";

/// What a field without a value holds.
inline constexpr char kClockNoValue[] = "null";

/// svc::ClockState.
inline constexpr auto kClockStateWords =
    std::to_array<std::string_view>({"none", "sync", "hold"});

/// svc::TimeSource.
inline constexpr auto kClockSourceWords =
    std::to_array<std::string_view>({"net", "dab", "app", "ret"});

/// svc_shell::SntpState.
inline constexpr auto kSntpStateWords =
    std::to_array<std::string_view>({"off", "on", "fail"});

/// Largest age and count shown: larger ones read as these.
inline constexpr std::int64_t kMaxShownAgeSeconds = 9999999;
inline constexpr std::uint32_t kMaxShownInvalidTimes = 999;

}  // namespace svc_shell
