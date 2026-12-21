// uses-cert: stamp-file GOLD 5AB2-5A6C-2E03-9DF0
/// @file
/// Test values of the brute-force guard tests: sizes of the failure runs and
/// the offsets around the wrap of the millisecond counter.
#pragma once

#include <cstdint>

namespace ble_maint_test {

/// Failed sessions driven through the guard, far beyond the wait cap.
constexpr std::uint32_t kFailuresBeyondCap = 100;

/// Milliseconds between the start of a run and the wrap of the counter.
constexpr std::uint32_t kNearWrapMs = 1000;

/// Milliseconds elapsed from the start of a run, crossing the counter wrap.
constexpr std::uint32_t kElapsedAcrossWrapMs = 1500;

}  // namespace ble_maint_test
