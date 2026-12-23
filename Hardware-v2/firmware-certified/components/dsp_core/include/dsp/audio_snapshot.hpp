// uses-cert: stamp-file GOLD A71C-85B9-0C71-57FD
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
#include "dsp/sound_settings.hpp"

namespace dsp {

/// The status at one moment.
// uses-cert: stamp GOLD D73A-F3D2-2052-9E1F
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
// uses-cert: stamp GOLD C2A8-666E-0891-7896
class AudioSnapshot {
public:
    /// Replaces the status.
    void publish(const DspSnapshot& status);

    /// Replaces the sweep of the meters; none when the program has none.
    void publishMeters(const std::optional<MeterSweep>& sweep);

    /// The sweep published last, if any; see its age.
    [[nodiscard]] std::optional<MeterSweep> meters() const;

    /// A copy of the status published last.
    [[nodiscard]] DspSnapshot latest() const;

private:
    mutable std::mutex mutex_;
    DspSnapshot status_{};
    std::optional<MeterSweep> meters_{};
};

}  // namespace dsp
