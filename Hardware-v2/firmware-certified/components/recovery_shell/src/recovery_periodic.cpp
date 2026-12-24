// uses-cert: stamp-file GOLD 22EC-1458-7EA8-6B0B
/// @file
/// The turn of the periodic task.

#include "recovery_shell/recovery_periodic.hpp"

#include "recovery/install_preconditions.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"

namespace recovery_shell {

/// The interval is looked at first: the board is read from the flash too.
// uses-cert: stamp GOLD 46C7-CA77-960F-2E09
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
