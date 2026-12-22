// uses-cert: stamp-file GOLD 6878-C4C2-2A21-4710
/// @file
/// Work of the loop that advances the restore and publishes its stage.
#pragma once

#include <atomic>

#include "compose/wrapped_millis.hpp"
#include "core/periodic.hpp"
#include "svc/playback_resume.hpp"
#include "svc/resume_status.hpp"

namespace compose {

/// Steps the restore on the loop task; any task reads the stage here, never
/// from the restore itself.
// uses-cert: stamp GOLD F1BD-A8B2-D966-5F33
class ResumeJob final : public core::IPeriodic, public svc::IResumeStatus {
public:
    /// The restore must outlive the job.
    explicit ResumeJob(svc::PlaybackResume& resume) noexcept;

    /// Does the step that is due at this instant.
    void tick(core::Instant<core::ms> now) override;

    /// The stage reached at the last tick.
    [[nodiscard]] svc::ResumeStage stage() const override;

private:
    svc::PlaybackResume& resume_;
    std::atomic<svc::ResumeStage> stage_{svc::ResumeStage::WaitingAnalog};
};

}  // namespace compose
