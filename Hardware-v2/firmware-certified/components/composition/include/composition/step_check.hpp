// uses-cert: stamp-file GOLD A6D1-33B6-7D8D-D52F
/// @file
/// The diag check of one start step: the step records, diag reads.
#pragma once

#include <mutex>

#include "diag/diag_check.hpp"
#include "platform/platform_error.hpp"

namespace composition {

/// The reading of a step that ended with this status: Passed with "ok", or
/// Failed with the name of the error.
[[nodiscard]] diag::Reading readingOf(const platform::PlatformStatus& status);

/// Keeps the last reading of a start step. Until the step records one, the
/// check reads NotRun, which blocks the confirmation like a failure.
// uses-cert: stamp GOLD BC3A-6D7B-95A5-0CDB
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
