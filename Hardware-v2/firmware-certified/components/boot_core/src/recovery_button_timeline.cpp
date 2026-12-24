// uses-cert: stamp-file GOLD 45E9-9DF0-AC36-E04E
/// @file
/// Sampling of the BOOT button over the recovery window.

#include "boot/recovery_button_timeline.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 242B-C271-D7CA-3DEC
RecoveryButtonTimeline::RecoveryButtonTimeline(
    core::Delay<core::ms> window, core::Delay<core::ms> hold) noexcept
    : window_(window), hold_(hold)
{
}

// uses-cert: stamp GOLD C18A-D334-0708-E9F8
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

// uses-cert: stamp GOLD 12F0-F6CA-AFC4-4C40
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

// uses-cert: stamp GOLD CCA0-69DA-D8CF-AA75
void RecoveryButtonTimeline::reset() noexcept
{
    phase_ = Phase::Armed;
    pressedSince_ = core::Delay<core::ms>{0};
    releasedRun_ = 0;
}

// uses-cert: stamp GOLD DF72-7513-6124-D314
void RecoveryButtonTimeline::sampleArmed(core::Delay<core::ms> elapsed,
    ButtonLevel level) noexcept
{
    if (level == ButtonLevel::Pressed && elapsed < window_) {
        startPress(elapsed);
    } else if (windowClosed(elapsed)) {
        phase_ = Phase::Expired;
    }
}

// uses-cert: stamp GOLD 6FDF-D30A-6A10-72B7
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

// uses-cert: stamp GOLD 78EB-B34D-FB2C-FB55
void RecoveryButtonTimeline::startPress(core::Delay<core::ms> elapsed) noexcept
{
    pressedSince_ = elapsed;
    releasedRun_ = 0;
    phase_ = Phase::Pressing;
}

// uses-cert: stamp GOLD B629-F4D3-34A7-4275
void RecoveryButtonTimeline::releasePress(
    core::Delay<core::ms> elapsed) noexcept
{
    releasedRun_ = 0;
    phase_ = windowClosed(elapsed) ? Phase::Expired : Phase::Armed;
}

// uses-cert: stamp GOLD 75FD-8190-E092-3573
bool RecoveryButtonTimeline::windowClosed(
    core::Delay<core::ms> elapsed) const noexcept
{
    return elapsed >= window_;
}

// uses-cert: stamp GOLD 9098-4F49-49FC-7428
core::Delay<core::ms> RecoveryButtonTimeline::held(
    core::Delay<core::ms> elapsed) const noexcept
{
    return elapsed - pressedSince_;
}

}  // namespace boot
