// uses-cert: stamp-file GOLD 6086-A407-3381-1FF7
/// @file
/// Test values of the brute-force guard tests: sizes of the failure runs and
/// the offsets around the wrap of the millisecond counter.
#pragma once

#include <cstdint>

namespace ble_maint_test {

/// Failed sessions driven through the guard, far beyond the wait cap.
constexpr std::uint32_t kFailuresBeyondCap = 100;

/// A short offset in milliseconds, added to the long-absence moments.
constexpr std::uint64_t kShortOffsetMs = 1000;

/// Milliseconds elapsed from the start of a run, inside the wait.
constexpr std::uint64_t kElapsedInsideWaitMs = 1500;

/// Moment of the first failure in the long-absence tests, in milliseconds.
constexpr std::uint64_t kFirstFailureMs = 1000;

/// Smallest difference that a signed 32-bit subtraction cannot represent.
constexpr std::uint64_t kSignedRangeMs = 2147483648;

/// Silence after the end of a wait that is past the signed 32-bit range.
constexpr std::uint64_t kLongAbsenceMs = kSignedRangeMs + kShortOffsetMs;

/// Thirty days without any attempt, in milliseconds.
constexpr std::uint64_t kThirtyDaysMs = 2592000000;

/// Value of the 32-bit millisecond counter at its wrap, in milliseconds.
constexpr std::uint64_t kCounterWrapMs = 4294967296;

}  // namespace ble_maint_test
