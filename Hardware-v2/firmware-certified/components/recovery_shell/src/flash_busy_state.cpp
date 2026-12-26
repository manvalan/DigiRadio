// uses-cert: stamp-file GOLD 5EE4-FAC3-2735-B92F
/// @file
/// The busy flash over its sources.

#include "recovery_shell/flash_busy_state.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD 3CB8-3668-BDFF-F605
FlashBusyState::FlashBusyState(const boot::IOtaState& update,
                               const SlotClaim& claim) noexcept
    : update_(update), claim_(claim)
{
}

// uses-cert: stamp GOLD B12E-73C2-44D4-2684
bool FlashBusyState::inProgress() const
{
    return update_.inProgress() || claim_.installing();
}

}  // namespace recovery_shell
