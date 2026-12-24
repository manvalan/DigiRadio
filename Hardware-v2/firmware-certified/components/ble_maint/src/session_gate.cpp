// uses-cert: stamp-file GOLD 3770-1327-A258-6E60
/// @file
/// Session gate: the guard, read on the 64-bit clock.

#include "ble_maint/session_gate.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD A45E-3DF1-7A2C-FA6A
SessionGate::SessionGate(BruteForceGuard& guard,
                         const core::IMonotonicClock& clock) noexcept
    : guard_(guard), clock_(clock)
{
}

// uses-cert: stamp GOLD F4C2-7C1B-0563-3EF2
SessionVerdict SessionGate::admit() const
{
    const bool waiting =
        guard_.remainingWait(clock_.now()) > core::Delay<core::ms>{0};
    return waiting ? SessionVerdict::Wait : SessionVerdict::Admit;
}

// uses-cert: stamp GOLD 7BB8-4176-AEE9-2681
void SessionGate::failed() { guard_.recordFailure(clock_.now()); }

// uses-cert: stamp GOLD 97C5-E4FE-D27C-D653
void SessionGate::succeeded() { guard_.recordSuccess(); }

}  // namespace ble_maint
