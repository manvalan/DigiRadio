// uses-cert: stamp-file GOLD C8C0-81E4-78C9-C471
/// @file
/// Session gate: the guard, read on the 64-bit clock.

#include "ble_maint/session_gate.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 8869-4CE4-0454-73ED
SessionGate::SessionGate(BruteForceGuard& guard,
                         const core::IMonotonicClock& clock) noexcept
    : guard_(guard), clock_(clock)
{
}

// uses-cert: stamp GOLD 8A2B-DBEF-DEFD-5226
SessionVerdict SessionGate::admit() const
{
    const bool waiting =
        guard_.remainingWait(clock_.now()) > core::Delay<core::ms>{0};
    return waiting ? SessionVerdict::Wait : SessionVerdict::Admit;
}

// uses-cert: stamp GOLD B2B3-6A67-9D60-8E3C
void SessionGate::failed()
{
    guard_.recordFailure(clock_.now());
    session_ = SessionState::None;
}

// uses-cert: stamp GOLD 0474-618D-7FB1-09C0
void SessionGate::succeeded()
{
    guard_.recordSuccess();
    session_ = SessionState::Active;
}

// uses-cert: stamp GOLD 9B57-986A-37CE-A1AE
void SessionGate::connectionChanged() noexcept
{
    session_ = SessionState::None;
}

// uses-cert: stamp GOLD 53B7-5851-64CF-F190
SessionState SessionGate::session() const noexcept { return session_; }

}  // namespace ble_maint
