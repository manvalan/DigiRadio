// uses-cert: stamp-file GOLD 5BE6-C769-18D6-2320
/// @file
/// Copy of the DSP status for tasks that may not use the bus.
#pragma once

#include <expected>
#include <mutex>
#include <optional>

#include "dsp/audio_settings.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/dsp_service.hpp"

namespace dsp {

/// The status at one moment.
// uses-cert: stamp GOLD 9C54-E962-7749-5128
struct DspSnapshot {
    /// Where the service stands.
    DspState state = DspState::AnalogOff;
    /// Cause of the last failed start.
    std::optional<DspError> lastError{};
    /// What the chip held when last read, or why it is not known.
    std::expected<AudioSettings, DspError> audio =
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
