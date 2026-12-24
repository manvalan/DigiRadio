// uses-cert: stamp-file GOLD E3B2-DA1E-A3F1-7E95
/// @file
/// Gate of the maintenance sessions: failed sessions close it for a while.
#pragma once

#include "ble_maint/brute_force_guard.hpp"
#include "core/monotonic_clock.hpp"

namespace ble_maint {

/// Whether a session that begins now may go on.
enum class SessionVerdict {
    /// The channel is free.
    Admit,
    /// Too many failed sessions: the client must wait.
    Wait,
};

/// The brute-force guard on the uptime clock. Its calls may come from any
/// task: the guard holds a mutex.
// uses-cert: stamp GOLD D35E-256F-5D01-814D
class SessionGate {
public:
    /// Works with the guard and the clock, which must outlive the gate.
    SessionGate(BruteForceGuard& guard,
                const core::IMonotonicClock& clock) noexcept;

    /// Whether a session that begins now may go on. Changes nothing.
    [[nodiscard]] SessionVerdict admit() const;

    /// A session ended with a wrong password: the guard counts it.
    void failed();

    /// A session ended well: the guard forgets the failures.
    void succeeded();

private:
    BruteForceGuard& guard_;
    const core::IMonotonicClock& clock_;
};

}  // namespace ble_maint
