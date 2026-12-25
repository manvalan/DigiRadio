// uses-cert: stamp-file GOLD D5C4-90E6-CC54-F6AD
/// @file
/// What a sleep does to the output: fade, restore and wake.
#pragma once

#include <cstdint>
#include <expected>

#include "svc/playback_view.hpp"
#include "svc/sleep_fade.hpp"
#include "svc/source_control.hpp"
#include "svc/source_ports.hpp"
#include "svc/volume_port.hpp"

namespace svc {

/// A command of the sleep failed.
enum class SleepOutputError : std::uint8_t { VolumeFailed, StandbyFailed };

/// Turns the steps of a sleep into commands. It reads the chosen volume and
/// cannot change it.
// uses-cert: stamp GOLD 447D-249D-BBB5-7A6F
class SleepOutput {
public:
    /// All must outlive this.
    SleepOutput(IVolume& volume, IStandby& standby,
                const IAnalogStatus& analog,
                const IPlaybackView& view) noexcept;

    /// Sets the chosen volume faded that far; nothing with the supply off.
    [[nodiscard]] std::expected<void, SleepOutputError> fade(
        FadeProgress progress);

    /// Sets the chosen volume back, leaving standby as it is; nothing with
    /// the supply off.
    [[nodiscard]] std::expected<void, SleepOutputError> restore();

    /// Restores the chosen volume, then leaves standby; nothing with the
    /// supply off.
    [[nodiscard]] std::expected<void, SleepOutputError> resume();

    /// Whether the analog supply is on.
    [[nodiscard]] bool powered() const;

private:
    /// Sets that volume on the output.
    [[nodiscard]] std::expected<void, SleepOutputError> set(
        core::VolumeLevel volume);

    IVolume& volume_;
    IStandby& standby_;
    const IAnalogStatus& analog_;
    const IPlaybackView& view_;
};

}  // namespace svc
