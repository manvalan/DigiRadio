// uses-cert: stamp-file GOLD B61F-93F7-E462-26F7
/// @file
/// Trial of the running image: the image state first, then the published
/// window and checks.

#include "boot/trial_snapshot.hpp"

#include <algorithm>
#include <array>
#include <utility>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

namespace {

/// Words of TrialWaiting, in its order.
constexpr auto kWaitingWords = std::to_array<std::string_view>(
    {kJsonWaitingNone, kJsonWaitingListening, kJsonWaitingChecks,
     kJsonWaitingSite});

/// The first thing missing of a trial on its way.
// uses-cert: stamp GOLD E32B-FBCF-6836-153F
TrialWaiting waitingOf(const TrialSnapshot& trial) noexcept
{
    if (trial.audio < trial.required) {
        return TrialWaiting::Listening;
    }
    return trial.pending.empty() ? TrialWaiting::Site : TrialWaiting::Checks;
}

}  // namespace

// uses-cert: stamp GOLD 1E7C-A22B-20EA-D2A3
TrialSnapshot trialSnapshot(const AnalogOnWindow& window,
                            const ConfirmProgress& progress,
                            core::Instant<core::ms> now)
{
    const core::Delay<core::s> required = progress.window();
    if (progress.stage() == ConfirmStage::Confirmed) {
        return TrialSnapshot{required, required, {}, TrialWaiting::None};
    }
    TrialSnapshot trial{std::min(window.matured(now), required), required,
                        progress.pendingChecks(), TrialWaiting::Site};
    trial.waiting = waitingOf(trial);
    return trial;
}

// uses-cert: stamp GOLD F6DA-B14C-EC10-FFB1
std::string_view trialWaitingName(TrialWaiting waiting) noexcept
{
    return kWaitingWords[std::to_underlying(waiting)];
}

}  // namespace boot
