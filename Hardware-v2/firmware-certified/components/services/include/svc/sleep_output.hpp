// uses-cert: stamp-file GOLD F2C9-4DF1-4441-485D
/// @file
/// What a sleep does to the output: fade, restore and wake.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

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
// uses-cert: stamp GOLD F2E3-2BDD-1F18-DAA0
class SleepOutput {
public:
    /// All must outlive this.
    SleepOutput(IVolume& volume, IStandby& standby,
                const IAnalogStatus& analog,
                const IPlaybackView& view) noexcept;

    /// Sets the chosen volume faded that far; nothing with the supply off,
    /// and nothing when that level is the chosen one or the one already set:
    /// every write of a fade lowers, so it passes a held sound.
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
    /// The level the fade has set, nothing outside a fade.
    std::optional<core::VolumeLevel> faded_{};
};

}  // namespace svc
