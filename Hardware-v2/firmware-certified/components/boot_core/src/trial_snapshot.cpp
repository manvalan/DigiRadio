// uses-cert: stamp-file GOLD 91CA-355A-7886-6372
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
// uses-cert: stamp GOLD C6A5-BA34-FEA6-8E0F
TrialWaiting waitingOf(const TrialSnapshot& trial,
                       core::Instant<core::ms> now) noexcept
{
    if (trial.audio < trial.required) {
        return TrialWaiting::Listening;
    }
    if (!trial.pending.empty()) {
        return TrialWaiting::Checks;
    }
    return now.fromOrigin()
                   < core::convertTo<core::ms>(stableUptimeFor(trial.required))
               ? TrialWaiting::Boot
               : TrialWaiting::Site;
}

}  // namespace

/// A window shorter than the hour is the one of a Release consent.
// uses-cert: stamp GOLD 8126-437F-FEDA-50EB
core::Delay<core::s> stableUptimeFor(core::Delay<core::s> required) noexcept
{
    return required < kConfirmAnalogWindow ? kReleaseStableUptime
                                           : kGuardStableUptime;
}

// uses-cert: stamp GOLD EBE0-D031-ED6A-A164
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
    trial.waiting = waitingOf(trial, now);
    return trial;
}

// uses-cert: stamp GOLD E6AA-69CC-A726-F87A
std::string_view trialWaitingName(TrialWaiting waiting) noexcept
{
    return kWaitingWords[std::to_underlying(waiting)];
}

}  // namespace boot
