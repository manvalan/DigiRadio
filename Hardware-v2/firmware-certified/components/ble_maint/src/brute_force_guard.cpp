// uses-cert: stamp-file GOLD 9949-6287-1924-CD9F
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
// uses-cert: stamp GOLD 825C-BFB8-2E70-B675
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
// uses-cert: stamp GOLD 582F-9B0A-5B24-0626
core::Delay<core::ms> remainingAt(core::Instant<core::ms> deadline,
    core::Instant<core::ms> now)
{
    return deadline > now ? deadline - now : core::Delay<core::ms>{0};
}

}  // namespace

// uses-cert: stamp GOLD 2152-132A-B393-2A94
void BruteForceGuard::recordFailure(core::Instant<core::ms> now)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (failures_ != std::numeric_limits<std::uint32_t>::max()) {
        ++failures_;
    }
    blockedUntil_ = now + waitAfterFailures(failures_);
}

// uses-cert: stamp GOLD 34B7-D3A6-37DD-E4EF
void BruteForceGuard::recordSuccess()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    failures_ = 0;
    blockedUntil_ = core::Instant<core::ms>{
        core::Delay<core::ms>{0}};
}

// uses-cert: stamp GOLD 94BC-7204-DB63-90B9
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
