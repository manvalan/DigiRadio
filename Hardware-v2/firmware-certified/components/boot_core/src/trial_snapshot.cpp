// uses-cert: stamp-file GOLD 1879-864A-43D7-0381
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
     kJsonWaitingBoot, kJsonWaitingSite});

/// The first thing missing of a trial on its way. Before the stable uptime
/// the boot is not yet recorded as holding, so no consent can confirm.
// uses-cert: stamp GOLD 3EC5-9CFD-2FB0-E671
TrialWaiting waitingOf(const TrialSnapshot& trial, ConsentScope scope,
                       core::Instant<core::ms> now) noexcept
{
    if (trial.audio < trial.required) {
        return TrialWaiting::Listening;
    }
    if (!trial.pending.empty()) {
        return TrialWaiting::Checks;
    }
    return now.fromOrigin()
                   < core::convertTo<core::ms>(stableUptimeFor(scope))
               ? TrialWaiting::Boot
               : TrialWaiting::Site;
}

}  // namespace

/// Every scope is named, so that a new one cannot take a value unseen.
// uses-cert: stamp GOLD 5FC5-438F-2CD6-7A35
core::Delay<core::s> stableUptimeFor(ConsentScope scope) noexcept
{
    switch (scope) {
    case ConsentScope::Release:
        return kReleaseStableUptime;
    case ConsentScope::Trial:
        break;
    }
    return kGuardStableUptime;
}

// uses-cert: stamp GOLD 3E25-A260-17EB-8B8B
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
    trial.waiting = waitingOf(trial, progress.scope(), now);
    return trial;
}

// uses-cert: stamp GOLD E6AA-69CC-A726-F87A
std::string_view trialWaitingName(TrialWaiting waiting) noexcept
{
    return kWaitingWords[std::to_underlying(waiting)];
}

}  // namespace boot
