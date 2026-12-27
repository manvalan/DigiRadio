// uses-cert: stamp-file GOLD 9C02-DAD6-8F12-1677
/// @file
/// Whether the running image is on trial, from the boot state.
#include "composition/boot_state_trial.hpp"

namespace composition {

// uses-cert: stamp GOLD B534-458A-6A74-1BAA
bool BootStateTrial::onTrial() const
{
    return state_.runningState() == boot::BootImageState::PendingVerify;
}

}  // namespace composition
