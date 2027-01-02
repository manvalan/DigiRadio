// uses-cert: stamp-file GOLD 24D3-61C2-0D8A-8600
/// @file
/// Gate of the maintenance sessions: failed sessions close it for a while.
#pragma once

#include <atomic>
#include <cstdint>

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

/// Whether an authenticated session runs on the maintenance link.
enum class SessionState : std::uint8_t {
    /// No session, or a connection that has not proved the password.
    None,
    /// A session whose password was accepted, on a connection still up.
    Active,
};

/// The brute-force guard on the uptime clock. Its calls may come from any
/// task: the guard holds a mutex. It also tells whether an authenticated
/// session runs: only a good password starts one, and a wrong password, a new
/// or lost connection or a stopped stack ends it, so a connection that never
/// proves the password never counts as a session.
// uses-cert: stamp GOLD 9260-5EB6-EFFF-ADAE
class SessionGate {
public:
    /// Works with the guard and the clock, which must outlive the gate.
    SessionGate(BruteForceGuard& guard,
                const core::IMonotonicClock& clock) noexcept;

    /// Whether a session that begins now may go on. Changes nothing.
    [[nodiscard]] SessionVerdict admit() const;

    /// A session ended with a wrong password: the guard counts it, and no
    /// session runs.
    void failed();

    /// A session ended well: the guard forgets the failures, and the
    /// session runs.
    void succeeded();

    /// A BLE connection began or ended, or the stack stopped: no session is
    /// authenticated on the link.
    void connectionChanged() noexcept;

    /// Whether an authenticated session runs now.
    [[nodiscard]] SessionState session() const noexcept;

private:
    BruteForceGuard& guard_;
    const core::IMonotonicClock& clock_;
    std::atomic<SessionState> session_{SessionState::None};
};

}  // namespace ble_maint
