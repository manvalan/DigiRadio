// uses-cert: stamp-file GOLD 1039-D44E-5237-75FB
/// @file
/// Sampling of the BOOT button over the recovery window.

#include "boot/recovery_button_timeline.hpp"

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD F73E-0594-63F5-B0C5
RecoveryButtonTimeline::RecoveryButtonTimeline(std::uint32_t windowMs,
                                               std::uint32_t holdMs) noexcept
    : windowMs_(windowMs), holdMs_(holdMs)
{
}

// uses-cert: stamp GOLD 19AF-A5A8-CD21-9E1C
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

// uses-cert: stamp GOLD 97C8-581F-2E75-5906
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

// uses-cert: stamp GOLD C02E-08ED-394A-C08C
void RecoveryButtonTimeline::reset() noexcept
{
    phase_ = Phase::Armed;
    pressedSinceMs_ = 0;
    releasedRun_ = 0;
}

// uses-cert: stamp GOLD 42EA-1AEB-000A-C0D4
void RecoveryButtonTimeline::sampleArmed(std::uint32_t elapsedMs,
                                         ButtonLevel level) noexcept
{
    if (level == ButtonLevel::Pressed && elapsedMs < windowMs_) {
        startPress(elapsedMs);
    } else if (windowClosed(elapsedMs)) {
        phase_ = Phase::Expired;
    }
}

// uses-cert: stamp GOLD 0CE5-C896-2668-2A32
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

// uses-cert: stamp GOLD 96B9-296E-3488-F72E
void RecoveryButtonTimeline::startPress(std::uint32_t elapsedMs) noexcept
{
    pressedSinceMs_ = elapsedMs;
    releasedRun_ = 0;
    phase_ = Phase::Pressing;
}

// uses-cert: stamp GOLD 6BDC-8F0F-A60B-77F3
void RecoveryButtonTimeline::releasePress(std::uint32_t elapsedMs) noexcept
{
    releasedRun_ = 0;
    phase_ = windowClosed(elapsedMs) ? Phase::Expired : Phase::Armed;
}

// uses-cert: stamp GOLD 9B6E-FB21-4FDA-73BD
bool RecoveryButtonTimeline::windowClosed(
    std::uint32_t elapsedMs) const noexcept
{
    return elapsedMs >= windowMs_;
}

// uses-cert: stamp GOLD 79B0-7002-76C3-2765
std::uint32_t RecoveryButtonTimeline::heldMs(
    std::uint32_t elapsedMs) const noexcept
{
    return elapsedMs - pressedSinceMs_;
}

}  // namespace boot
