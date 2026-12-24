// uses-cert: stamp-file GOLD 8535-A051-2CC7-38B2
/// @file
/// What a sleep does to the output: fade, standby and wake.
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

/// How going to standby ended.
enum class SilenceOutcome : std::uint8_t {
    Silenced,
    /// The analog supply is off: there is nothing to silence.
    AnalogOff,
};

/// Turns the steps of a sleep into commands. It reads the chosen volume and
/// cannot change it.
// uses-cert: stamp GOLD A0BD-F5E7-2F01-D598
class SleepOutput {
public:
    /// All must outlive this.
    SleepOutput(IVolume& volume, IStandby& standby,
                const IAnalogStatus& analog,
                const IPlaybackView& view) noexcept;

    /// Sets the chosen volume faded that far; nothing with the supply off.
    [[nodiscard]] std::expected<void, SleepOutputError> fade(
        FadeProgress progress);

    /// Enters standby, then restores the chosen volume. A standby that
    /// fails leaves the volume faded.
    [[nodiscard]] std::expected<SilenceOutcome, SleepOutputError> silence();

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
