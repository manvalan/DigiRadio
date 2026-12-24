// uses-cert: stamp-file GOLD 5815-E800-F0DD-4BAB
/// @file
/// The turn of the periodic task.

#include "recovery_shell/recovery_periodic.hpp"

#include "recovery/install_preconditions.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

/// The interval is looked at first: the board is read from the flash too.
// uses-cert: stamp GOLD F608-4A1A-743B-3D22
void RecoveryPeriodic::tick(core::Instant<core::ms> now)
{
    if (last_ && now < *last_ + kRecoveryInterval) {
        return;
    }
    if (!recovery::InstallPreconditions::checkBoard(parts_.facts.board())) {
        return;
    }
    if (parts_.slot.submitJob(parts_.job)) {
        last_ = now;
    }
}

}  // namespace recovery_shell
