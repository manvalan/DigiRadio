// uses-cert: stamp-file GOLD 34A3-E8A0-4086-B508
/// @file
/// Gate of the maintenance sessions: failed sessions close it for a while.
#pragma once

#include "ble_maint/brute_force_guard.hpp"
#include "ble_maint/wide_clock.hpp"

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
// uses-cert: stamp GOLD 065E-10C9-47D8-4D4A
class SessionGate {
public:
    /// Works with the guard and the clock, which must outlive the gate.
    SessionGate(BruteForceGuard& guard, const IWideClock& clock) noexcept;

    /// Whether a session that begins now may go on. Changes nothing.
    [[nodiscard]] SessionVerdict admit() const;

    /// A session ended with a wrong password: the guard counts it.
    void failed();

    /// A session ended well: the guard forgets the failures.
    void succeeded();

private:
    BruteForceGuard& guard_;
    const IWideClock& clock_;
};

}  // namespace ble_maint
