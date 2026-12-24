// uses-cert: stamp-file GOLD 67DA-DDFF-7674-C9B7
/// @file
/// Timeline that reads the BOOT button in the recovery window and decides
/// whether the user asked for the safe image.
#pragma once

#include <cstdint>

#include "boot/button.hpp"
#include "core/quantity.hpp"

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
// uses-cert: stamp GOLD 2843-3DC1-D859-DC0E
class RecoveryButtonTimeline {
public:
    /// Sets the window in which a press must start and the time it must be
    /// held to select the safe image.
    RecoveryButtonTimeline(core::Delay<core::ms> window,
                           core::Delay<core::ms> hold) noexcept;

    /// Feeds one sample of the button taken at the given elapsed time.
    void sample(core::Delay<core::ms> elapsed,
        ButtonLevel level) noexcept;

    /// Decision for the button at the last sample.
    [[nodiscard]] ButtonAction action() const noexcept;

    /// Returns to the initial state, so that the next press starts afresh.
    void reset() noexcept;

private:
    /// Phase of the timeline, from waiting for a press to a final decision.
    enum class Phase { Armed, Pressing, Completed, Expired };

    /// Handles a sample while no press is in progress.
    void sampleArmed(core::Delay<core::ms> elapsed,
        ButtonLevel level) noexcept;

    /// Handles a sample while a press is in progress.
    void samplePressing(core::Delay<core::ms> elapsed,
        ButtonLevel level) noexcept;

    /// Opens a press that began at the given elapsed time.
    void startPress(core::Delay<core::ms> elapsed) noexcept;

    /// Ends a press after a confirmed release.
    void releasePress(core::Delay<core::ms> elapsed) noexcept;

    /// True once the window has closed at the given elapsed time.
    [[nodiscard]] bool windowClosed(
        core::Delay<core::ms> elapsed) const noexcept;

    /// How long the current press has been held at the given elapsed time.
    [[nodiscard]] core::Delay<core::ms> held(
        core::Delay<core::ms> elapsed) const noexcept;

    core::Delay<core::ms> window_;
    core::Delay<core::ms> hold_;
    core::Delay<core::ms> pressedSince_{0};
    std::uint8_t releasedRun_ = 0;
    Phase phase_ = Phase::Armed;
};

}  // namespace boot
