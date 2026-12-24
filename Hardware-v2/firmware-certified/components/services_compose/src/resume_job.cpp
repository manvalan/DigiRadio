// uses-cert: stamp-file GOLD E111-7A23-13E5-363B
/// @file
/// One step of the restore per round.

#include "compose/resume_job.hpp"

namespace compose {

// uses-cert: stamp GOLD A5E6-588F-2473-B878
ResumeJob::ResumeJob(svc::PlaybackResume& resume) noexcept : resume_(resume)
{
}

// uses-cert: stamp GOLD C9EC-1302-43D9-AA7E
void ResumeJob::tick(core::Instant<core::ms> now)
{
    // A failed step keeps the stage and is retried by the restore.
    static_cast<void>(resume_.step(now));
    stage_ = resume_.stage();
}

// uses-cert: stamp GOLD CBD1-2248-3381-D26F
svc::ResumeStage ResumeJob::stage() const { return stage_; }

}  // namespace compose
