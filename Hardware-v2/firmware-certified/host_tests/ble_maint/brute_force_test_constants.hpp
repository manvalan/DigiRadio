// uses-cert: stamp-file GOLD FE33-C223-DD2C-779D
/// @file
/// Test values of the brute-force guard tests: sizes of the failure runs and
/// the offsets around the wrap of the millisecond counter.
#pragma once

#include <cstdint>

#include "core/quantity.hpp"

namespace ble_maint_test {

/// Failed sessions driven through the guard, far beyond the wait cap.
constexpr std::uint32_t kFailuresBeyondCap = 100;

/// A short offset in milliseconds, added to the long-absence moments.
constexpr core::Delay<core::ms> kShortOffset{1000};

/// Milliseconds elapsed from the start of a run, inside the wait.
constexpr core::Delay<core::ms> kElapsedInsideWait{1500};

/// Moment of the first failure in the long-absence tests, in milliseconds.
constexpr core::Delay<core::ms> kFirstFailure{1000};

/// Smallest difference that a signed 32-bit subtraction cannot represent.
constexpr core::Delay<core::ms> kSignedRange{2147483648};

/// Silence after the end of a wait that is past the signed 32-bit range.
constexpr core::Delay<core::ms> kLongAbsence = kSignedRange + kShortOffset;

/// Thirty days without any attempt, in milliseconds.
constexpr core::Delay<core::ms> kThirtyDays{2592000000};

/// Value of the 32-bit millisecond counter at its wrap, in milliseconds.
constexpr core::Delay<core::ms> kCounterWrap{4294967296};

}  // namespace ble_maint_test
