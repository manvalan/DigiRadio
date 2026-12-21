// uses-cert: stamp-file GOLD D917-B112-CA9A-0307
/// @file
/// Timeline that reads the BOOT button in the recovery window and decides
/// whether the user asked for the safe image.
#pragma once

#include <cstdint>

#include "boot/button.hpp"

namespace boot {

/// What the boot path does about the recovery button at this moment.
enum class ButtonAction { None, Waiting, GoToSafe };

/// Follows BOOT over the recovery window. A press that starts while the window
/// is open and is held for the hold time selects the safe image, even when the
/// hold ends after the window. A press that starts after it is ignored.
/// Release bounces shorter than the debounce count do not end a press.
///
/// The elapsed time given to sample() counts from the start of the window,
/// which is the boot.
// uses-cert: stamp GOLD ABBD-0754-0038-E10E
class RecoveryButtonTimeline {
public:
    /// Sets the window in which a press must start and the time it must be
    /// held to select the safe image.
    RecoveryButtonTimeline(std::uint32_t windowMs,
                           std::uint32_t holdMs) noexcept;

    /// Feeds one sample of the button taken at the given uptime.
    void sample(std::uint32_t elapsedMs, ButtonLevel level) noexcept;

    /// Decision for the button at the last sample.
    [[nodiscard]] ButtonAction action() const noexcept;

    /// Returns to the initial state, so that the next press starts afresh.
    void reset() noexcept;

private:
    /// Phase of the timeline, from waiting for a press to a final decision.
    enum class Phase { Armed, Pressing, Completed, Expired };

    /// Handles a sample while no press is in progress.
    void sampleArmed(std::uint32_t elapsedMs, ButtonLevel level) noexcept;

    /// Handles a sample while a press is in progress.
    void samplePressing(std::uint32_t elapsedMs, ButtonLevel level) noexcept;

    /// Opens a press that began at the given uptime.
    void startPress(std::uint32_t elapsedMs) noexcept;

    /// Ends a press after a confirmed release.
    void releasePress(std::uint32_t elapsedMs) noexcept;

    /// True once the window has closed at the given uptime.
    [[nodiscard]] bool windowClosed(std::uint32_t elapsedMs) const noexcept;

    /// Milliseconds the current press has been held at the given uptime.
    [[nodiscard]] std::uint32_t heldMs(std::uint32_t elapsedMs) const noexcept;

    std::uint32_t windowMs_;
    std::uint32_t holdMs_;
    std::uint32_t pressedSinceMs_ = 0;
    std::uint8_t releasedRun_ = 0;
    Phase phase_ = Phase::Armed;
};

}  // namespace boot
