// uses-cert: stamp-file GOLD EAFB-9065-D683-7668
/// @file
/// Session gate: the guard, read on the 64-bit clock.

#include "ble_maint/session_gate.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 8C9D-7395-EE5B-C8B1
SessionGate::SessionGate(BruteForceGuard& guard,
                         const IWideClock& clock) noexcept
    : guard_(guard), clock_(clock)
{
}

// uses-cert: stamp GOLD 47C0-6955-4292-2F77
SessionVerdict SessionGate::admit() const
{
    const bool waiting = guard_.waitMs(clock_.nowMs()) > 0;
    return waiting ? SessionVerdict::Wait : SessionVerdict::Admit;
}

// uses-cert: stamp GOLD D9C7-5BCF-F220-EFD7
void SessionGate::failed() { guard_.recordFailure(clock_.nowMs()); }

// uses-cert: stamp GOLD 47B1-B3E5-68C2-0C09
void SessionGate::succeeded() { guard_.recordSuccess(); }

}  // namespace ble_maint
