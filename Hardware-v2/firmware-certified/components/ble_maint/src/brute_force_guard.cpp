// uses-cert: stamp-file GOLD 410F-08E4-5270-A51B
/// @file
/// Brute-force guard implementation: doubling wait, compared across the wrap.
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
/// signed difference keeps the answer right when the counter wraps.
// uses-cert: stamp GOLD 3959-5B84-A9DE-3F8D
std::uint32_t remainingAt(std::uint32_t deadlineMs, std::uint32_t nowMs)
{
    const auto ahead = static_cast<std::int32_t>(deadlineMs - nowMs);
    if (ahead <= 0) {
        return 0;
    }
    return static_cast<std::uint32_t>(ahead);
}

}  // namespace

// uses-cert: stamp GOLD 24B2-01E0-6B2A-3FBB
void BruteForceGuard::recordFailure(std::uint32_t nowMs)
{
    if (failures_ != std::numeric_limits<std::uint32_t>::max()) {
        ++failures_;
    }
    blockedUntilMs_ = nowMs + waitAfterFailures(failures_);
}

// uses-cert: stamp GOLD 16D5-6F61-83F4-956F
void BruteForceGuard::recordSuccess()
{
    failures_ = 0;
    blockedUntilMs_ = 0;
}

// uses-cert: stamp GOLD D580-00BA-98B5-9D8D
std::uint32_t BruteForceGuard::waitMs(std::uint32_t nowMs) const
{
    if (failures_ < kBleFailuresBeforeWait) {
        return 0;
    }
    return remainingAt(blockedUntilMs_, nowMs);
}

}  // namespace ble_maint
