// uses-cert: stamp-file GOLD 1039-D44E-5237-75FB
/// @file
/// Sampling of the BOOT button over the recovery window.

#include "boot/recovery_button_timeline.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD D72F-34B7-05AD-60D8
RecoveryButtonTimeline::RecoveryButtonTimeline(std::uint32_t windowMs,
                                               std::uint32_t holdMs) noexcept
    : windowMs_(windowMs), holdMs_(holdMs)
{
}

// uses-cert: stamp GOLD B179-0674-4CC4-E295
void RecoveryButtonTimeline::sample(std::uint32_t elapsedMs,
                                    ButtonLevel level) noexcept
{
    switch (phase_) {
    case Phase::Armed:
        sampleArmed(elapsedMs, level);
        break;
    case Phase::Pressing:
        samplePressing(elapsedMs, level);
        break;
    case Phase::Completed:
    case Phase::Expired:
        break;
    }
}

// uses-cert: stamp GOLD 0392-013E-0B98-3D24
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

// uses-cert: stamp GOLD F294-A4AA-63D8-322F
void RecoveryButtonTimeline::reset() noexcept
{
    phase_ = Phase::Armed;
    pressedSinceMs_ = 0;
    releasedRun_ = 0;
}

// uses-cert: stamp GOLD 863B-7C98-8232-8A04
void RecoveryButtonTimeline::sampleArmed(std::uint32_t elapsedMs,
                                         ButtonLevel level) noexcept
{
    if (level == ButtonLevel::Pressed && elapsedMs < windowMs_) {
        startPress(elapsedMs);
    } else if (windowClosed(elapsedMs)) {
        phase_ = Phase::Expired;
    }
}

// uses-cert: stamp GOLD 8894-B5BD-61DE-3311
void RecoveryButtonTimeline::samplePressing(std::uint32_t elapsedMs,
                                            ButtonLevel level) noexcept
{
    if (level == ButtonLevel::Released) {
        releasedRun_ = static_cast<std::uint8_t>(releasedRun_ + 1);
    } else {
        releasedRun_ = 0;
    }
    if (releasedRun_ >= kDebounceSamples) {
        releasePress(elapsedMs);
    } else if (heldMs(elapsedMs) >= holdMs_) {
        phase_ = Phase::Completed;
    }
}

// uses-cert: stamp GOLD C878-E710-461D-B763
void RecoveryButtonTimeline::startPress(std::uint32_t elapsedMs) noexcept
{
    pressedSinceMs_ = elapsedMs;
    releasedRun_ = 0;
    phase_ = Phase::Pressing;
}

// uses-cert: stamp GOLD 37DD-B99F-D7D3-F3CB
void RecoveryButtonTimeline::releasePress(std::uint32_t elapsedMs) noexcept
{
    releasedRun_ = 0;
    phase_ = windowClosed(elapsedMs) ? Phase::Expired : Phase::Armed;
}

// uses-cert: stamp GOLD 0D49-0E33-2F06-6C31
bool RecoveryButtonTimeline::windowClosed(
    std::uint32_t elapsedMs) const noexcept
{
    return elapsedMs >= windowMs_;
}

// uses-cert: stamp GOLD F1D3-5654-4046-0E8D
std::uint32_t RecoveryButtonTimeline::heldMs(
    std::uint32_t elapsedMs) const noexcept
{
    return elapsedMs - pressedSinceMs_;
}

}  // namespace boot
