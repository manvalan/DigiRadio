// uses-cert: stamp-file GOLD F9DC-1573-5E91-FBD0
/// @file
/// The retries left for a level that was not written, and when the next one
/// is due.
#pragma once

#include <cstddef>
#include <optional>

#include "dsp/boot_instant.hpp"
#include "dsp/dsp_service_constants.hpp"

namespace dsp {

/// The retries of one write: as many as kEnhanceRetryWaits, each after its
/// wait. A new one has them all.
// uses-cert: stamp GOLD A0AB-2299-99D0-57C1
class RetrySchedule {
public:
    /// Whether no retry is left.
    // uses-cert: stamp GOLD E76C-B7CA-A191-D426
    [[nodiscard]] bool spent() const noexcept
    {
        return used_ == kEnhanceRetryWaits.size();
    }

    /// Starts the wait of the next retry at this instant, unless it runs
    /// already. Only while not spent.
    // uses-cert: stamp GOLD 2EB3-CCE9-1DC2-797A
    void start(BootInstant now) noexcept
    {
        if (!due_) {
            due_ = now.after(kEnhanceRetryWaits[used_]);
        }
    }

    /// Whether the wait started is over.
    // uses-cert: stamp GOLD AC80-A6DE-957E-2D17
    [[nodiscard]] bool dueAt(BootInstant now) const noexcept
    {
        return due_ && now >= *due_;
    }

    /// Takes one retry, now made.
    // uses-cert: stamp GOLD 9AA5-2F3D-5B7E-13CD
    void take() noexcept
    {
        ++used_;
        due_.reset();
    }

private:
    std::size_t used_ = 0;
    std::optional<BootInstant> due_{};
};

}  // namespace dsp
