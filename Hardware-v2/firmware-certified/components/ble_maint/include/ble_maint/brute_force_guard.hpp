// uses-cert: stamp-file GOLD F01D-C951-D415-DCB4
/// @file
/// Brute-force guard of the maintenance BLE: each failed session makes the
/// next attempt wait longer, so that guessing the password becomes slow.
#pragma once

#include <cstdint>

namespace ble_maint {

/// Counts the failed maintenance sessions and tells how long to wait. The
/// count lives in RAM: a reboot clears it, a risk accepted and documented.
// uses-cert: stamp GOLD FD02-1491-6B4D-2702
class BruteForceGuard {
public:
    /// Records a failed session that started at nowMs.
    void recordFailure(std::uint32_t nowMs);

    /// Forgets every failure after a session that succeeded.
    void recordSuccess();

    /// Milliseconds to wait at nowMs; zero when the channel is free.
    std::uint32_t waitMs(std::uint32_t nowMs) const;

private:
    /// Failed sessions since the last success, saturating at the maximum.
    std::uint32_t failures_ = 0;

    /// Millisecond counter value at which the current wait ends.
    std::uint32_t blockedUntilMs_ = 0;
};

}  // namespace ble_maint
