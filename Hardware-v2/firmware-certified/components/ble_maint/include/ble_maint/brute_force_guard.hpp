// uses-cert: stamp-file GOLD 2AA5-786F-D862-45ED
/// @file
/// Brute-force guard of the maintenance BLE: each failed session makes the
/// next attempt wait longer, so that guessing the password becomes slow.
#pragma once

#include <cstdint>

namespace ble_maint {

/// Counts the failed maintenance sessions and tells how long to wait. The
/// count lives in RAM: a reboot clears it, a risk accepted and documented.
// uses-cert: stamp GOLD E6F6-0D5D-76F8-0130
class BruteForceGuard {
public:
    /// Records a failed session that started at nowMs.
    void recordFailure(std::uint64_t nowMs);

    /// Forgets every failure after a session that succeeded.
    void recordSuccess();

    /// Milliseconds to wait at nowMs; zero when the channel is free.
    std::uint64_t waitMs(std::uint64_t nowMs) const;

private:
    /// Failed sessions since the last success, saturating at the maximum.
    std::uint32_t failures_ = 0;

    /// Millisecond clock value at which the current wait ends. 64 bits, so
    /// that the clock cannot wrap while the channel is still blocked.
    std::uint64_t blockedUntilMs_ = 0;
};

}  // namespace ble_maint
