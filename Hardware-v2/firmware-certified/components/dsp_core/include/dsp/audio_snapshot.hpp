// uses-cert: stamp-file GOLD E986-3200-8148-058E
/// @file
/// Copy of the DSP status for tasks that may not use the bus.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "dsp/audio_settings.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/command_clock.hpp"
#include "dsp/core_watch.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/enhancements_read.hpp"
#include "dsp/meter_sweep.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/sound_settings.hpp"

#include "dsp/optical_state.hpp"
#include "dsp/playing_sound.hpp"

namespace dsp {

/// The status at one moment.
// uses-cert: stamp GOLD 4789-79F2-0A09-4588
struct DspSnapshot {
    /// Where the service stands.
    DspState state = DspState::AnalogOff;
    /// Cause of the last failed start.
    std::optional<DspError> lastError{};
    /// What the chip held when last read, or why it is not known.
    std::expected<AudioSettings, DspError> audio =
        std::unexpected(DspError::NotPowered);
    /// What was known of the core.
    CoreView core{};
    /// When this status was taken.
    BootInstant takenAt{};
    /// Enhancement levels the chip held when last read, or why not known.
    std::expected<EnhancementLevels, DspError> enhancements =
        std::unexpected(DspError::NotPowered);
    /// The wanted sound, whether or not the chip runs.
    SoundSettings sound{};
};

/// Last published status. The DSP task publishes; any task reads.
// uses-cert: stamp GOLD FA1B-4719-A48B-0F9C
class AudioSnapshot {
public:
    /// Replaces the status.
    void publish(const DspSnapshot& status);

    /// Replaces the sweep of the meters; none when the program has none.
    void publishMeters(const std::optional<MeterSweep>& sweep);

    /// The sweep published last, if any; see its age.
    [[nodiscard]] std::optional<MeterSweep> meters() const;

    /// Replaces what the chip holds of the mixer; none when not known.
    void publishMixer(const std::optional<MixerChipState>& held);

    /// What the chip held of the mixer when last read, if known.
    [[nodiscard]] std::optional<MixerChipState> mixer() const;

    /// Replaces what the optical output is known to be; none when nobody
    /// switches it.
    void publishOptical(std::optional<mixer::OpticalState> held);

    /// What the optical output was known to be, if anybody switches it.
    [[nodiscard]] std::optional<mixer::OpticalState> optical() const;

    /// Replaces the sound that plays.
    void publishSound(const PlayingSound& playing);

    /// The sound published last; none before the first tick that ran.
    [[nodiscard]] std::optional<PlayingSound> sound() const;

    /// Replaces the longest time of each kind of command.
    void publishLongest(const LongestCommands& longest);

    /// The longest times published last.
    [[nodiscard]] LongestCommands longest() const;

    /// A copy of the status published last.
    [[nodiscard]] DspSnapshot latest() const;

private:
    mutable std::mutex mutex_;
    DspSnapshot status_{};
    std::optional<MeterSweep> meters_{};
    std::optional<MixerChipState> mixer_{};
    std::optional<mixer::OpticalState> optical_{};
    std::optional<PlayingSound> sound_{};
    LongestCommands longest_{};
};

}  // namespace dsp
