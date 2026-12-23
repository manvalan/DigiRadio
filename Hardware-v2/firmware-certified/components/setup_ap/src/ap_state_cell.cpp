// uses-cert: stamp-file GOLD 396A-1CE1-F246-F2F6
/// @file
/// Atomic publication of the access point state.

#include "setup_ap/ap_state_cell.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD 4F11-17F4-9C53-5127
void ApStateCell::publish(ApState state, ApFault fault) noexcept
{
    state_.store(state);
    fault_.store(fault);
}

// uses-cert: stamp GOLD 800B-4DF4-1EA4-E2D2
ApState ApStateCell::state() const noexcept
{
    return state_.load();
}

// uses-cert: stamp GOLD 0783-964B-E14B-ACE4
ApFault ApStateCell::fault() const noexcept
{
    return fault_.load();
}

}  // namespace setup_ap
