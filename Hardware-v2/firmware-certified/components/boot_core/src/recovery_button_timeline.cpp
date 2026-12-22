// uses-cert: stamp-file GOLD 225A-B083-D9CE-6BCE
/// @file
/// Sampling of the BOOT button over the recovery window.

#include "boot/recovery_button_timeline.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD EADF-9506-D57A-8585
RecoveryButtonTimeline::RecoveryButtonTimeline(
    core::Delay<core::ms> window, core::Delay<core::ms> hold) noexcept
    : window_(window), hold_(hold)
{
}

// uses-cert: stamp GOLD 58CB-E791-0C02-53B7
void RecoveryButtonTimeline::sample(core::Delay<core::ms> elapsed,
    ButtonLevel level) noexcept
{
    switch (phase_) {
    case Phase::Armed:
        sampleArmed(elapsed, level);
        break;
    case Phase::Pressing:
        samplePressing(elapsed, level);
        break;
    case Phase::Completed:
    case Phase::Expired:
        break;
    }
}

// uses-cert: stamp GOLD 8987-9E76-5A48-C676
ButtonAction RecoveryButtonTimeline::action() const noexcept
{
    if (phase_ == Phase::Completed) {
        return ButtonAction::GoToSafe;
    }
    if (phase_ == Phase::Expired) {
        return ButtonAction::None;
    }
    return ButtonAction::Waiting;
}

// uses-cert: stamp GOLD BCE6-4899-F204-C276
void RecoveryButtonTimeline::reset() noexcept
{
    phase_ = Phase::Armed;
    pressedSince_ = core::Delay<core::ms>{0};
    releasedRun_ = 0;
}

// uses-cert: stamp GOLD EA9E-8C83-BC34-C14C
void RecoveryButtonTimeline::sampleArmed(core::Delay<core::ms> elapsed,
    ButtonLevel level) noexcept
{
    if (level == ButtonLevel::Pressed && elapsed < window_) {
        startPress(elapsed);
    } else if (windowClosed(elapsed)) {
        phase_ = Phase::Expired;
    }
}

// uses-cert: stamp GOLD 8627-033C-893E-7AF5
void RecoveryButtonTimeline::samplePressing(core::Delay<core::ms> elapsed,
    ButtonLevel level) noexcept
{
    if (level == ButtonLevel::Released) {
        releasedRun_ = static_cast<std::uint8_t>(releasedRun_ + 1);
    } else {
        releasedRun_ = 0;
    }
    if (releasedRun_ >= kDebounceSamples) {
        releasePress(elapsed);
    } else if (held(elapsed) >= hold_) {
        phase_ = Phase::Completed;
    }
}

// uses-cert: stamp GOLD 924D-3011-5376-5BC4
void RecoveryButtonTimeline::startPress(core::Delay<core::ms> elapsed) noexcept
{
    pressedSince_ = elapsed;
    releasedRun_ = 0;
    phase_ = Phase::Pressing;
}

// uses-cert: stamp GOLD 7F97-12F3-DE0B-FCE0
void RecoveryButtonTimeline::releasePress(
    core::Delay<core::ms> elapsed) noexcept
{
    releasedRun_ = 0;
    phase_ = windowClosed(elapsed) ? Phase::Expired : Phase::Armed;
}

// uses-cert: stamp GOLD 1830-29F2-4E14-2723
bool RecoveryButtonTimeline::windowClosed(
    core::Delay<core::ms> elapsed) const noexcept
{
    return elapsed >= window_;
}

// uses-cert: stamp GOLD 2502-86C1-F199-E559
core::Delay<core::ms> RecoveryButtonTimeline::held(
    core::Delay<core::ms> elapsed) const noexcept
{
    return elapsed - pressedSince_;
}

}  // namespace boot
