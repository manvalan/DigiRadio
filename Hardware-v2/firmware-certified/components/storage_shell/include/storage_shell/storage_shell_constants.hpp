// uses-cert: stamp-file GOLD 9E8E-84EA-5BBF-1B7E
/// @file
/// Unit conversions of the storage adapters.
#pragma once

#include <cstdint>

namespace storage_shell {

/// Milliseconds in one second.
inline constexpr std::uint64_t kMillisPerSecond = 1000;

/// Microseconds in one millisecond.
inline constexpr std::int64_t kMicrosPerMilli = 1000;

}  // namespace storage_shell
