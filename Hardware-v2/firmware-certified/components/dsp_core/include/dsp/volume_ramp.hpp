// uses-cert: stamp-file GOLD 48B3-CD4A-C4F0-E590
/// @file
/// Volume that moves in small steps on the ADAU1452.
#pragma once

#include <expected>

#include "dsp/audio_constants.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/volume_readback.hpp"

namespace dsp {

/// Owner of the master volume. No channel ever changes by more than
/// kVolumeStepDb in one write.
// uses-cert: stamp GOLD 4623-548E-5D9A-CC90
class VolumeRamp {
public:
    /// Uses the writer and delay, which must outlive this object.
    // uses-cert: stamp GOLD A701-D304-1646-30AB
    VolumeRamp(SafeloadWriter& writer, IDspDelay& delay) noexcept
        : writer_(writer), delay_(delay) {}

    /// Steps to the target from the levels the chip holds, loading both
    /// channels and the loudness level. It starts at the lower channel and
    /// first brings the other one there. NaN and targets above kMaxVolumeDb
    /// are a bad argument; targets below kMinVolumeDb end in silence.
    std::expected<void, DspError> rampTo(
        const ChannelLevels& from, double targetDb);

    /// Volume of the last step that was written completely, or the start of
    /// the last ramp; kStartVolumeDb before the first one.
    // uses-cert: stamp GOLD AE47-78BA-1C98-64D9
    [[nodiscard]] double volumeDb() const noexcept { return currentDb_; }

private:
    std::expected<void, DspError> balance(const ChannelLevels& from);
    std::expected<void, DspError> writeStep(double db);

    SafeloadWriter& writer_;
    IDspDelay& delay_;
    double currentDb_ = kStartVolumeDb;
};

}  // namespace dsp
