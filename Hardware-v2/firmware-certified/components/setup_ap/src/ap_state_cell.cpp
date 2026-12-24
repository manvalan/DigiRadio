// uses-cert: stamp-file GOLD A840-721E-8D21-98F3
/// @file
/// Atomic publication of the access point state.

#include "setup_ap/ap_state_cell.hpp"

namespace setup_ap {

// uses-cert: stamp GOLD 0C7A-D013-547E-900D
void ApStateCell::publish(ApState state, ApFault fault) noexcept
{
    state_.store(state);
    fault_.store(fault);
}

// uses-cert: stamp GOLD 931F-7ECB-C7A2-5074
ApState ApStateCell::state() const noexcept
{
    return state_.load();
}

// uses-cert: stamp GOLD 3FF2-1431-9D8B-4468
ApFault ApStateCell::fault() const noexcept
{
    return fault_.load();
}

}  // namespace setup_ap
