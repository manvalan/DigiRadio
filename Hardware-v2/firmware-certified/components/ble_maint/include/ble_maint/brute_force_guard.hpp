// uses-cert: stamp-file GOLD 30B2-95DC-14E1-C75F
/// @file
/// Brute-force guard of the maintenance BLE: each failed session makes the
/// next attempt wait longer, so that guessing the password becomes slow.
#pragma once

#include <cstdint>
#include <mutex>

namespace ble_maint {

/// Counts the failed maintenance sessions and tells how long to wait. The
/// count lives in RAM: a reboot clears it, a risk accepted and documented.
/// The password endpoint (HTTP task) and the maintenance service (BLE task)
/// use the same guard, so every call holds the mutex.
// uses-cert: stamp GOLD AB37-56E2-115E-0161
class BruteForceGuard {
public:
    /// Records a failed session that started at nowMs.
    void recordFailure(std::uint64_t nowMs);

    /// Forgets every failure after a session that succeeded.
    void recordSuccess();

    /// Milliseconds to wait at nowMs; zero when the channel is free.
    std::uint64_t waitMs(std::uint64_t nowMs) const;

private:
    /// Held by every public call while it reads or writes the two counters.
    mutable std::mutex mutex_;

    /// Failed sessions since the last success, saturating at the maximum.
    std::uint32_t failures_ = 0;

    /// Millisecond clock value at which the current wait ends. 64 bits, so
    /// that the clock cannot wrap while the channel is still blocked.
    std::uint64_t blockedUntilMs_ = 0;
};

}  // namespace ble_maint
