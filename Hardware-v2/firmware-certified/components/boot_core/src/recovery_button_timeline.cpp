// uses-cert: stamp-file GOLD 225A-B083-D9CE-6BCE
/// @file
/// Sampling of the BOOT button over the recovery window.

#include "boot/recovery_button_timeline.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD C520-09C1-497B-B1BE
RecoveryButtonTimeline::RecoveryButtonTimeline(
    core::Delay<core::ms> window, core::Delay<core::ms> hold) noexcept
    : window_(window), hold_(hold)
{
}

// uses-cert: stamp GOLD F66C-DDC4-D6F3-BD71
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

// uses-cert: stamp GOLD CB58-AC5D-5FB4-C96E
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

// uses-cert: stamp GOLD F61E-16A3-4A3F-056B
void RecoveryButtonTimeline::reset() noexcept
{
    phase_ = Phase::Armed;
    pressedSince_ = core::Delay<core::ms>{0};
    releasedRun_ = 0;
}

// uses-cert: stamp GOLD AFD4-460D-33D5-EE48
void RecoveryButtonTimeline::sampleArmed(core::Delay<core::ms> elapsed,
    ButtonLevel level) noexcept
{
    if (level == ButtonLevel::Pressed && elapsed < window_) {
        startPress(elapsed);
    } else if (windowClosed(elapsed)) {
        phase_ = Phase::Expired;
    }
}

// uses-cert: stamp GOLD D50E-EEE1-BC17-2816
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

// uses-cert: stamp GOLD 3BCA-BD0A-739F-3D96
void RecoveryButtonTimeline::startPress(core::Delay<core::ms> elapsed) noexcept
{
    pressedSince_ = elapsed;
    releasedRun_ = 0;
    phase_ = Phase::Pressing;
}

// uses-cert: stamp GOLD 60DB-E0C2-EC6F-7DA7
void RecoveryButtonTimeline::releasePress(
    core::Delay<core::ms> elapsed) noexcept
{
    releasedRun_ = 0;
    phase_ = windowClosed(elapsed) ? Phase::Expired : Phase::Armed;
}

// uses-cert: stamp GOLD 623A-9C08-095D-9F06
bool RecoveryButtonTimeline::windowClosed(
    core::Delay<core::ms> elapsed) const noexcept
{
    return elapsed >= window_;
}

// uses-cert: stamp GOLD 2597-4E1F-7D56-0049
core::Delay<core::ms> RecoveryButtonTimeline::held(
    core::Delay<core::ms> elapsed) const noexcept
{
    return elapsed - pressedSince_;
}

}  // namespace boot
