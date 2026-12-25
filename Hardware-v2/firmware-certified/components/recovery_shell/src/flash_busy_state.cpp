// uses-cert: stamp-file GOLD 4B3C-1BE0-95A6-D02D
/// @file
/// The busy flash over its sources.

#include "recovery_shell/flash_busy_state.hpp"

namespace recovery_shell {

// uses-cert: stamp GOLD D673-81B3-FA63-1BDF
FlashBusyState::FlashBusyState(const boot::IOtaState& update) noexcept
    : update_(update)
{
}

// uses-cert: stamp GOLD 1017-4EC8-1A6E-7306
bool FlashBusyState::inProgress() const
{
    return update_.inProgress();
}

}  // namespace recovery_shell
