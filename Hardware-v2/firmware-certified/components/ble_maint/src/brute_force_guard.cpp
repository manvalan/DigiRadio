// uses-cert: stamp-file GOLD C089-6FC0-E5BA-F716
/// @file
/// Brute-force guard implementation: doubling wait on a 64-bit clock.
#include "ble_maint/brute_force_guard.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>

#include "ble_maint/ble_constants.hpp"

namespace ble_maint {

namespace {

/// Wait that follows the given number of failures: none before the
/// threshold, then the base doubled at each further failure, up to the cap.
/// The loop stops at the cap, so the doubling never overflows.
// uses-cert: stamp GOLD 9D34-1E05-6627-08BE
std::uint32_t waitAfterFailures(std::uint32_t failures)
{
    if (failures < kBleFailuresBeforeWait) {
        return 0;
    }
    std::uint32_t wait = kBleBaseWaitMs;
    for (std::uint32_t extra = failures - kBleFailuresBeforeWait;
         extra > 0 && wait < kBleMaxWaitMs; --extra) {
        wait *= 2;
    }
    return std::min(wait, kBleMaxWaitMs);
}

/// Milliseconds from nowMs to the deadline, zero once it has passed. The
/// clock is 64 bits wide, so no subtraction can wrap and no sign is needed.
// uses-cert: stamp GOLD E69C-47F0-BB65-3042
std::uint64_t remainingAt(std::uint64_t deadlineMs, std::uint64_t nowMs)
{
    return deadlineMs > nowMs ? deadlineMs - nowMs : 0;
}

}  // namespace

// uses-cert: stamp GOLD 49A3-E68E-D4C2-C1AD
void BruteForceGuard::recordFailure(std::uint64_t nowMs)
{
    if (failures_ != std::numeric_limits<std::uint32_t>::max()) {
        ++failures_;
    }
    blockedUntilMs_ = nowMs + waitAfterFailures(failures_);
}

// uses-cert: stamp GOLD 5D60-71D1-87A0-D82D
void BruteForceGuard::recordSuccess()
{
    failures_ = 0;
    blockedUntilMs_ = 0;
}

// uses-cert: stamp GOLD 4A79-190A-3F78-B8C2
std::uint64_t BruteForceGuard::waitMs(std::uint64_t nowMs) const
{
    if (failures_ < kBleFailuresBeforeWait) {
        return 0;
    }
    return remainingAt(blockedUntilMs_, nowMs);
}

}  // namespace ble_maint
