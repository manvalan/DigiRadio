// uses-cert: stamp-file GOLD 4606-FC6D-048F-D115
/// @file
/// Work of the loop that keeps the source of the DSP aligned.
#pragma once

#include <atomic>
#include <cstdint>

#include "core/periodic.hpp"
#include "svc/resume_status.hpp"
#include "svc/source_selector.hpp"

namespace compose {

/// What is known of the route after the last round.
enum class RouteView : std::uint8_t { Pending, Routed, Failed };

/// Syncs the selector once the restore has chosen the source, so that the
/// source the selector was born with is never routed in its place.
// uses-cert: stamp GOLD D0A0-1DBB-F850-C925
class SourceSyncJob final : public core::IPeriodic {
public:
    /// Both must outlive the job.
    SourceSyncJob(svc::SourceSelector& selector,
                  const svc::IResumeStatus& resume) noexcept;

    /// Syncs, unless the restore is still before the station.
    void tick(core::Instant<core::ms> now) override;

    /// The route at the last tick; any task may ask.
    [[nodiscard]] RouteView route() const noexcept;

private:
    svc::SourceSelector& selector_;
    const svc::IResumeStatus& resume_;
    std::atomic<RouteView> route_{RouteView::Pending};
};

}  // namespace compose
