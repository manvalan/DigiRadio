// uses-cert: stamp-file GOLD 8D25-AEBC-11B6-BF0B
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

namespace dsp {

/// The status at one moment.
// uses-cert: stamp GOLD 7044-52DB-73EC-A236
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
