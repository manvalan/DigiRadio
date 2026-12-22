// uses-cert: stamp-file GOLD 8C2E-07E7-E71E-0C90
/// @file
/// Trial of the running image: the image state first, then the published
/// window and checks.

#include "boot/trial_snapshot.hpp"

#include <algorithm>

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD CE9E-3742-7DC0-2277
TrialSnapshot trialSnapshot(const AnalogOnWindow& window,
                            const ConfirmProgress& progress,
                            core::Instant<core::ms> now)
{
    if (progress.stage() == ConfirmStage::Confirmed) {
        return TrialSnapshot{kConfirmAnalogWindow, {}};
    }
    return TrialSnapshot{std::min(window.matured(now), kConfirmAnalogWindow),
                         progress.pendingChecks()};
}

}  // namespace boot
