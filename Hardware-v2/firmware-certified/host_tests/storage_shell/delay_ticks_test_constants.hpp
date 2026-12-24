// uses-cert: stamp-file GOLD C839-74D2-6572-6F92
/// @file
/// Rates and waits of the tick rounding tests.
#pragma once

#include <cstdint>
#include <limits>

namespace storage_shell_test {

/// Tick rate of ten milliseconds per tick.
inline constexpr std::uint32_t kSlowRate = 100;

/// Tick rate of one millisecond per tick.
inline constexpr std::uint32_t kFastRate = 1000;

/// Wait of exactly one tick at the slow rate.
inline constexpr std::uint32_t kTickAtSlowRateMs = 10;

/// Wait just longer than one tick at the slow rate.
inline constexpr std::uint32_t kJustOverOneTickMs = 11;

/// Short wait at the fast rate.
inline constexpr std::uint32_t kShortWaitMs = 5;

/// Largest wait, and largest tick count, that 32 bits hold.
inline constexpr std::uint32_t kLargest =
    std::numeric_limits<std::uint32_t>::max();

}  // namespace storage_shell_test
