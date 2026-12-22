// uses-cert: stamp-file GOLD 5D42-95CB-BA2C-44C0
/// @file
/// One step of the restore per round.

#include "compose/resume_job.hpp"

namespace compose {

// uses-cert: stamp GOLD D928-B210-EAEC-7F21
ResumeJob::ResumeJob(svc::PlaybackResume& resume) noexcept : resume_(resume)
{
}

// uses-cert: stamp GOLD 40CF-012C-231D-A233
void ResumeJob::tick(core::Instant<core::ms> now)
{
    // A failed step keeps the stage and is retried by the restore.
    static_cast<void>(resume_.step(wrappedMillis(now)));
    stage_ = resume_.stage();
}

// uses-cert: stamp GOLD 91D8-22A9-0705-6ADC
svc::ResumeStage ResumeJob::stage() const { return stage_; }

}  // namespace compose
