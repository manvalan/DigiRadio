// uses-cert: stamp-file GOLD AF21-8A38-F549-7468
/// @file
/// The alignment of the source, after the restore.

#include "compose/source_sync_job.hpp"

namespace compose {

// uses-cert: stamp GOLD 76C6-0CED-31A2-09D2
SourceSyncJob::SourceSyncJob(svc::SourceSelector& selector,
                             const svc::IResumeStatus& resume) noexcept
    : selector_(selector), resume_(resume)
{
}

// uses-cert: stamp GOLD C781-9473-B8AA-A7AC
void SourceSyncJob::tick(core::Instant<core::ms> /*now*/)
{
    const svc::ResumeStage stage = resume_.stage();
    if (stage == svc::ResumeStage::WaitingAnalog ||
        stage == svc::ResumeStage::StartupVolume ||
        stage == svc::ResumeStage::Source) {
        route_ = RouteView::Pending;
        return;
    }
    route_ = selector_.sync() ? RouteView::Routed : RouteView::Failed;
}

// uses-cert: stamp GOLD 6BBF-1B1E-18D2-5360
RouteView SourceSyncJob::route() const noexcept { return route_; }

}  // namespace compose
