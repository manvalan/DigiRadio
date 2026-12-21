// uses-cert: stamp-file GOLD 4002-95A9-70A1-54C5
/// @file
/// Volume that moves in small steps on the ADAU1452.
#pragma once

#include <expected>

#include "dsp/audio_constants.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"

namespace dsp {

/// Owner of the master volume. No channel ever changes by more than
/// kVolumeStepDb in one write.
// uses-cert: stamp GOLD B11D-FB14-25F2-680B
class VolumeRamp {
public:
    /// Uses the writer and delay, which must outlive this object.
    // uses-cert: stamp GOLD A701-D304-1646-30AB
    VolumeRamp(SafeloadWriter& writer, IDspDelay& delay) noexcept
        : writer_(writer), delay_(delay) {}

    /// Steps from the current volume to the target, loading both channels
    /// and the loudness level. NaN and targets above kMaxVolumeDb are a bad
    /// argument; targets below kMinVolumeDb end in silence.
    std::expected<void, DspError> rampTo(double targetDb);

    /// Volume of the last step that was written completely.
    // uses-cert: stamp GOLD AE47-78BA-1C98-64D9
    [[nodiscard]] double volumeDb() const noexcept { return currentDb_; }

private:
    std::expected<void, DspError> realign();
    std::expected<void, DspError> writeStep(double db);

    SafeloadWriter& writer_;
    IDspDelay& delay_;
    double currentDb_ = kStartVolumeDb;
    // Level of a step that was started and not confirmed; else currentDb_.
    double attemptedDb_ = kStartVolumeDb;
};

}  // namespace dsp
