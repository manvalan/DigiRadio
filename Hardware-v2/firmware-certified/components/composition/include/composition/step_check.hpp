// uses-cert: stamp-file GOLD F155-15D0-252F-DC7D
/// @file
/// The diag check of one start step: the step records, diag reads.
#pragma once

#include <mutex>

#include "core/monotonic_clock.hpp"
#include "diag/diag_check.hpp"
#include "platform/platform_error.hpp"

namespace composition {

/// The reading of a step that ended with this status at the given instant:
/// Passed with "ok", or Failed with the name of the error. A pass without an
/// instant would never count for the confirm.
[[nodiscard]] diag::Reading readingOf(const platform::PlatformStatus& status,
                                      core::Instant<core::ms> at);

/// Keeps the last reading of a start step. Until the step records one, the
/// check reads NotRun, which blocks the confirmation like a failure.
// uses-cert: stamp GOLD 04DE-D441-DD74-72CE
class StepCheck final : public diag::IDiagCheck {
public:
    /// Keeps the reading; the start step is its only writer.
    void record(const diag::Reading& reading);

    /// The last reading kept, NotRun before the first.
    [[nodiscard]] diag::Reading read() const override;

private:
    mutable std::mutex lock_;
    diag::Reading reading_{};
};

}  // namespace composition
