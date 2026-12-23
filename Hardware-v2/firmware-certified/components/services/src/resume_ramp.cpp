// uses-cert: stamp-file GOLD C520-874D-08B1-D7C9
/// @file
/// The steps of the climb back to the saved volume.

#include "svc/resume_ramp.hpp"

#include <algorithm>
#include <utility>

#include "svc/playback_constants.hpp"

namespace svc {

namespace {

/// One step above that level, no higher than the end of the climb.
// uses-cert: stamp GOLD E9B7-34ED-6CAF-C7CB
core::VolumeLevel stepAbove(core::VolumeLevel at, core::VolumeLevel to)
{
    const core::Level<core::ddB> raised{
        at.value().value() + kResumeRampStep.value()};
    return *core::VolumeLevel::make(std::min(raised, to.value()));
}

}  // namespace

// uses-cert: stamp GOLD E0A4-07CC-FFE9-38F2
ResumeRamp::ResumeRamp(IVolume& volume) noexcept : volume_(volume) {}

// uses-cert: stamp GOLD E530-3B85-B670-9F06
void ResumeRamp::arm()
{
    const std::lock_guard lock(mutex_);
    climb_.reset();
    cancelled_ = false;
}

// uses-cert: stamp GOLD BD66-E594-044F-1B12
void ResumeRamp::start(core::VolumeLevel saved)
{
    const std::lock_guard lock(mutex_);
    const auto from = std::min(saved, kStartupVolumeMax);
    const auto to = std::min(saved, kResumeVolumeMax);
    climb_.reset();
    if (!cancelled_ && from < to) {
        climb_ = Climb{from, to};
    }
}

// uses-cert: stamp GOLD 02EF-2CEC-2874-8824
void ResumeRamp::cancel()
{
    const std::lock_guard lock(mutex_);
    climb_.reset();
    cancelled_ = true;
}

// The lock is held while the step is set, so that a cancel cannot be
// overtaken by a step already on its way.
// uses-cert: stamp GOLD 4271-ABF4-C566-74EB
void ResumeRamp::tick(core::Instant<core::ms> /*now*/)
{
    const std::lock_guard lock(mutex_);
    if (!climb_ || std::exchange(climb_->fresh, false)) {
        return;
    }
    const auto next = stepAbove(climb_->at, climb_->to);
    if (!volume_.setVolume(next)) {
        return;
    }
    climb_->at = next;
    if (next == climb_->to) {
        climb_.reset();
    }
}

}  // namespace svc
