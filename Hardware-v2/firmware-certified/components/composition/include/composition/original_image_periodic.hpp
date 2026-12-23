// uses-cert: stamp-file GOLD 9AF9-90E2-05C1-96DC
/// @file
/// The search of the original image, submitted from a periodic task.
#pragma once

#include <optional>

#include "composition/original_image_job.hpp"
#include "core/periodic.hpp"
#include "core/point.hpp"
#include "net_shell/background_job.hpp"

namespace composition {

/// Submits the search at the first turn, then every kOriginalRetryWait while
/// something is still unknown. It never blocks: the search runs on the long
/// worker.
// uses-cert: stamp GOLD 2D9D-0D98-46F3-0DB2
class OriginalImagePeriodic final : public core::IPeriodic {
public:
    /// Binds the slot of the worker and the job; both outlive the work.
    // uses-cert: stamp GOLD 621D-B6D7-6826-59F6
    OriginalImagePeriodic(net_shell::IJobSlot& slot,
                          OriginalImageJob& job) noexcept
        : slot_(slot), job_(job)
    {
    }

    /// Submits the search when it is due.
    void tick(core::Instant<core::ms> now) override;

private:
    net_shell::IJobSlot& slot_;
    OriginalImageJob& job_;
    /// Instant of the last search taken; a refused one is not recorded.
    std::optional<core::Instant<core::ms>> last_{};
};

}  // namespace composition
