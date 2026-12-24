// uses-cert: stamp-file GOLD EAFF-2FB8-4E83-7EBC
/// @file
/// The trial of the running image as GET /api/system/version reads it.
#pragma once

#include <expected>

#include "api/trial_progress.hpp"
#include "boot/analog_on_window.hpp"
#include "boot/confirm_progress.hpp"
#include "core/monotonic_clock.hpp"

namespace diag {

/// api::ITrialProgress over the confirmation gate of the board: the snapshot
/// of boot::trialSnapshot(), with each check under its diag name. It reads
/// published values only, so any task may call it.
// uses-cert: stamp GOLD 6A95-A8B9-5D9F-CFD8
class BoardTrialProgress final : public api::ITrialProgress {
public:
    /// Reads the window, the progress and the clock, which must outlive it.
    BoardTrialProgress(const boot::AnalogOnWindow& window,
                       const boot::ConfirmProgress& progress,
                       const core::IMonotonicClock& clock) noexcept;

    /// The trial now; it never fails.
    [[nodiscard]] std::expected<api::TrialProgressView, api::PortFailure>
    progress() const override;

private:
    const boot::AnalogOnWindow& window_;
    const boot::ConfirmProgress& gate_;
    const core::IMonotonicClock& clock_;
};

}  // namespace diag
