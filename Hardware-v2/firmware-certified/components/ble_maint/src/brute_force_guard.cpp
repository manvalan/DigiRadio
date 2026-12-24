// uses-cert: stamp-file GOLD 9E02-1407-41C4-AA05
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
// uses-cert: stamp GOLD 7A9A-AE75-E122-999A
core::Delay<core::ms> waitAfterFailures(std::uint32_t failures)
{
    if (failures < kBleFailuresBeforeWait) {
        return core::Delay<core::ms>{0};
    }
    core::Delay<core::ms> wait = kBleBaseWait;
    for (std::uint32_t extra = failures - kBleFailuresBeforeWait;
         extra > 0 && wait < kBleMaxWait; --extra) {
        wait = wait * 2;
    }
    return std::min(wait, kBleMaxWait);
}

/// Time from now to the deadline, zero once it has passed.
// uses-cert: stamp GOLD 35CD-283B-7DEE-4833
core::Delay<core::ms> remainingAt(core::Instant<core::ms> deadline,
    core::Instant<core::ms> now)
{
    return deadline > now ? deadline - now : core::Delay<core::ms>{0};
}

}  // namespace

// uses-cert: stamp GOLD 2DEF-5F9E-C469-D996
void BruteForceGuard::recordFailure(core::Instant<core::ms> now)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (failures_ != std::numeric_limits<std::uint32_t>::max()) {
        ++failures_;
    }
    blockedUntil_ = now + waitAfterFailures(failures_);
}

// uses-cert: stamp GOLD EE5D-A69C-1AEF-7CB0
void BruteForceGuard::recordSuccess()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    failures_ = 0;
    blockedUntil_ = core::Instant<core::ms>{
        core::Delay<core::ms>{0}};
}

// uses-cert: stamp GOLD C9B2-3E1C-854D-1ED0
core::Delay<core::ms> BruteForceGuard::remainingWait(
    core::Instant<core::ms> now) const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (failures_ < kBleFailuresBeforeWait) {
        return core::Delay<core::ms>{0};
    }
    return remainingAt(blockedUntil_, now);
}

}  // namespace ble_maint
