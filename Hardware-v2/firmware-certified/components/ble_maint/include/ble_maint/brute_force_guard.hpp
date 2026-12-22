// uses-cert: stamp-file GOLD 09CE-2F02-3482-667E
/// @file
/// Brute-force guard of the maintenance BLE: each failed session makes the
/// next attempt wait longer, so that guessing the password becomes slow.
#pragma once

#include <cstdint>
#include <mutex>

#include "core/point.hpp"

namespace ble_maint {

/// Counts the failed maintenance sessions and tells how long to wait. The
/// count lives in RAM: a reboot clears it, a risk accepted and documented.
/// The password endpoint (HTTP task) and the maintenance service (BLE task)
/// use the same guard, so every call holds the mutex.
// uses-cert: stamp GOLD 275B-03BA-906E-7C88
class BruteForceGuard {
public:
    /// Records a failed session that started now.
    void recordFailure(core::Instant<core::ms> now);

    /// Forgets every failure after a session that succeeded.
    void recordSuccess();

    /// Time still to wait now; zero when the channel is free.
    core::Delay<core::ms> remainingWait(core::Instant<core::ms> now) const;

private:
    /// Held by every public call while it reads or writes the two counters.
    mutable std::mutex mutex_;

    /// Failed sessions since the last success, saturating at the maximum.
    std::uint32_t failures_ = 0;

    /// Instant at which the current wait ends.
    core::Instant<core::ms> blockedUntil_{core::Delay<core::ms>{0}};
};

}  // namespace ble_maint
