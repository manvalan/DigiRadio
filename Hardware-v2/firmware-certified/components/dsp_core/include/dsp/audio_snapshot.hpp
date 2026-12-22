// uses-cert: stamp-file GOLD 2617-D6D9-BEAA-1CCA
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
#include "dsp/path_state.hpp"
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
// uses-cert: stamp GOLD 213F-C31D-D4D5-4F6F
class AudioSnapshot {
public:
    /// Replaces the status.
    void publish(const DspSnapshot& status);

    /// A copy of the status published last.
    [[nodiscard]] DspSnapshot latest() const;

    /// Replaces the output mute and test signal.
    void publishPaths(const PathState& paths);

    /// The output mute and test signal published last.
    [[nodiscard]] PathState latestPaths() const;

private:
    mutable std::mutex mutex_;
    DspSnapshot status_{};
    PathState paths_{};
};

}  // namespace dsp
