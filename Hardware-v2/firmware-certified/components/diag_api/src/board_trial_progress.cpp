// uses-cert: stamp-file GOLD B637-0B44-0EB6-AB2B
/// @file
/// Translation of the trial snapshot into the view of the version route.

#include "diag_api/board_trial_progress.hpp"

#include <cstddef>

#include "boot/trial_snapshot.hpp"
#include "diag/diag_checks.hpp"

namespace diag {

namespace {

/// The diag name of a check: the boot checks have their own, and the last
/// one is the summary of the peripherals.
// uses-cert: stamp GOLD A52D-E023-351A-FFDC
const char* nameOf(boot::CheckId check) noexcept
{
    const auto at = static_cast<std::size_t>(check);
    return at < kBootCheckNames.size() ? kBootCheckNames[at]
                                       : kPeripheralsName;
}

}  // namespace

// uses-cert: stamp GOLD E609-D040-C4D5-CA24
BoardTrialProgress::BoardTrialProgress(
    const boot::AnalogOnWindow& window, const boot::ConfirmProgress& progress,
    const core::IMonotonicClock& clock) noexcept
    : window_(window), gate_(progress), clock_(clock)
{
}

std::expected<api::TrialProgressView, api::PortFailure>
// uses-cert: stamp GOLD C749-FB36-012E-1E68
BoardTrialProgress::progress() const
{
    const boot::TrialSnapshot trial =
        boot::trialSnapshot(window_, gate_, clock_.now());
    api::TrialProgressView view{trial.audio, trial.required, {},
                                trial.waiting};
    for (const boot::CheckId check : trial.pending) {
        if (auto name = api::CheckName::make(nameOf(check))) {
            view.pending.push_back(*std::move(name));
        }
    }
    return view;
}

}  // namespace diag
