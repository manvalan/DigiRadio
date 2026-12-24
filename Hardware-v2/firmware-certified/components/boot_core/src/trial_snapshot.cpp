// uses-cert: stamp-file GOLD E650-CECB-F5F7-51E7
/// @file
/// Trial of the running image: the image state first, then the published
/// window and checks.

#include "boot/trial_snapshot.hpp"

#include <algorithm>

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 2F10-5189-BBB6-CC71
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
