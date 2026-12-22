// uses-cert: stamp-file GOLD 6374-4F76-A6C3-7920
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
#include "dsp/sound_settings.hpp"

namespace dsp {

/// The status at one moment.
// uses-cert: stamp GOLD 68BF-52D0-2010-7710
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
    /// The wanted sound, whether or not the chip runs.
    SoundSettings sound{};
};

/// Last published status. The DSP task publishes; any task reads.
// uses-cert: stamp GOLD 7F73-FEB8-5AB1-854C
class AudioSnapshot {
public:
    /// Replaces the status.
    void publish(const DspSnapshot& status);

    /// A copy of the status published last.
    [[nodiscard]] DspSnapshot latest() const;

private:
    mutable std::mutex mutex_;
    DspSnapshot status_{};
};

}  // namespace dsp
