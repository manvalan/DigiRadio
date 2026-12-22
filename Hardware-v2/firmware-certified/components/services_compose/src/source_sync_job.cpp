// uses-cert: stamp-file GOLD 3490-5EAC-4BE8-FB97
/// @file
/// The alignment of the source, after the restore.

#include "compose/source_sync_job.hpp"

namespace compose {

// uses-cert: stamp GOLD E3EF-FFFE-972E-EEAB
SourceSyncJob::SourceSyncJob(svc::SourceSelector& selector,
                             const svc::IResumeStatus& resume) noexcept
    : selector_(selector), resume_(resume)
{
}

// uses-cert: stamp GOLD 208C-BC25-376E-5097
void SourceSyncJob::tick(core::Instant<core::ms> /*now*/)
{
    const svc::ResumeStage stage = resume_.stage();
    if (stage == svc::ResumeStage::WaitingAnalog ||
        stage == svc::ResumeStage::Source) {
        route_ = RouteView::Pending;
        return;
    }
    route_ = selector_.sync() ? RouteView::Routed : RouteView::Failed;
}

// uses-cert: stamp GOLD 27C6-2382-577D-DC41
RouteView SourceSyncJob::route() const noexcept { return route_; }

}  // namespace compose
