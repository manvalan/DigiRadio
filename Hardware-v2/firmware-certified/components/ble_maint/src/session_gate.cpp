// uses-cert: stamp-file GOLD 0A48-8002-FF90-AA41
/// @file
/// Session gate: the guard, read on the 64-bit clock.

#include "ble_maint/session_gate.hpp"

namespace ble_maint {

// uses-cert: stamp GOLD 927B-E8F8-0391-D6BE
SessionGate::SessionGate(BruteForceGuard& guard,
                         const core::IMonotonicClock& clock) noexcept
    : guard_(guard), clock_(clock)
{
}

// uses-cert: stamp GOLD 8E95-C036-C118-9F4D
SessionVerdict SessionGate::admit() const
{
    const bool waiting =
        guard_.remainingWait(clock_.now()) > core::Delay<core::ms>{0};
    return waiting ? SessionVerdict::Wait : SessionVerdict::Admit;
}

// uses-cert: stamp GOLD 324B-BF1E-24CE-1B51
void SessionGate::failed() { guard_.recordFailure(clock_.now()); }

// uses-cert: stamp GOLD E184-90C2-B191-CDCC
void SessionGate::succeeded() { guard_.recordSuccess(); }

}  // namespace ble_maint
