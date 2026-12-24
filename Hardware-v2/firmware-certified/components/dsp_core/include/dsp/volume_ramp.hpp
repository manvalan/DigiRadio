// uses-cert: stamp-file GOLD 1C35-64C8-2302-176E
/// @file
/// Volume that moves in small steps on the ADAU1452.
#pragma once

#include <expected>

#include "dsp/audio_constants.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/sound_modes.hpp"
#include "dsp/volume_readback.hpp"

namespace dsp {

/// Owner of the master volume and of the loudness level. No channel ever
/// changes by more than kVolumeStepDb in one write.
// uses-cert: stamp GOLD 647C-CE3A-904F-5D6A
class VolumeRamp {
public:
    /// Uses the writer and delay, which must outlive this object.
    // uses-cert: stamp GOLD A701-D304-1646-30AB
    VolumeRamp(SafeloadWriter& writer, IDspDelay& delay) noexcept
        : writer_(writer), delay_(delay) {}

    /// Steps to the target from the levels the chip holds, loading both
    /// channels and, with the loudness On, the loudness level too. It starts
    /// at the lower channel and first brings the other one there. NaN and
    /// targets above kMaxVolumeDb are a bad argument; targets below
    /// kMinVolumeDb end in silence.
    std::expected<void, DspError> rampTo(
        const ChannelLevels& from, double targetDb);

    /// Off writes the word the program ships to the loudness level, and the
    /// ramps leave it alone from now on; On makes it follow the volume,
    /// starting at the lower of the levels held. The mode is kept even if
    /// the write fails.
    std::expected<void, DspError> setLoudness(
        LoudnessMode mode, const ChannelLevels& held);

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
    LoudnessMode loudness_ = LoudnessMode::Off;
};

}  // namespace dsp
