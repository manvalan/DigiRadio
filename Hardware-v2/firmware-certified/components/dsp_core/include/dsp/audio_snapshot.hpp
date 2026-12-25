// uses-cert: stamp-file GOLD EC09-C280-4E30-6138
/// @file
/// Copy of the DSP status for tasks that may not use the bus.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "dsp/audio_settings.hpp"
#include "dsp/boot_instant.hpp"
#include "dsp/core_watch.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/enhancements_read.hpp"
#include "dsp/meter_sweep.hpp"
#include "dsp/mixer_chip_state.hpp"
#include "dsp/sound_settings.hpp"

#include "dsp/optical_state.hpp"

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
// uses-cert: stamp GOLD 7C77-B273-5AF8-C18D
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

    /// A copy of the status published last.
    [[nodiscard]] DspSnapshot latest() const;

private:
    mutable std::mutex mutex_;
    DspSnapshot status_{};
    std::optional<MeterSweep> meters_{};
    std::optional<MixerChipState> mixer_{};
    std::optional<mixer::OpticalState> optical_{};
};

}  // namespace dsp
