// uses-cert: stamp-file GOLD CD8A-EB56-CE42-9A69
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
// uses-cert: stamp GOLD 7CBA-3EAD-6C34-C3D8
TrialWaiting waitingOf(const TrialSnapshot& trial) noexcept
{
    if (trial.audio < trial.required) {
        return TrialWaiting::Listening;
    }
    return trial.pending.empty() ? TrialWaiting::Site : TrialWaiting::Checks;
}

}  // namespace

// uses-cert: stamp GOLD 036D-6D2A-1AAC-F575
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

// uses-cert: stamp GOLD E6AA-69CC-A726-F87A
std::string_view trialWaitingName(TrialWaiting waiting) noexcept
{
    return kWaitingWords[std::to_underlying(waiting)];
}

}  // namespace boot
