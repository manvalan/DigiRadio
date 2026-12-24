// uses-cert: stamp-file GOLD 3FC5-ADF3-1701-E2C5
/// @file
/// The steps of the climb back to the saved volume.

#include "svc/resume_ramp.hpp"

#include <algorithm>
#include <utility>

#include "svc/playback_constants.hpp"

namespace svc {

namespace {

/// One step above that level, no higher than the end of the climb.
// uses-cert: stamp GOLD D791-1797-38AA-DEE0
core::VolumeLevel stepAbove(core::VolumeLevel at, core::VolumeLevel to)
{
    const core::Level<core::ddB> raised{
        at.value().value() + kResumeRampStep.value()};
    return *core::VolumeLevel::make(std::min(raised, to.value()));
}

}  // namespace

// uses-cert: stamp GOLD 5F50-BB49-6A64-7B32
ResumeRamp::ResumeRamp(IVolume& volume) noexcept : volume_(volume) {}

// uses-cert: stamp GOLD B3BA-156F-BBAE-354A
void ResumeRamp::arm()
{
    const std::lock_guard lock(mutex_);
    climb_.reset();
    cancelled_ = false;
}

// uses-cert: stamp GOLD 580B-5961-E825-1696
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

// uses-cert: stamp GOLD CD9F-2DED-FE42-D6B2
void ResumeRamp::cancel()
{
    const std::lock_guard lock(mutex_);
    climb_.reset();
    cancelled_ = true;
}

// The lock is held while the step is set, so that a cancel cannot be
// overtaken by a step already on its way.
// uses-cert: stamp GOLD 77C8-1062-0465-27A9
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
