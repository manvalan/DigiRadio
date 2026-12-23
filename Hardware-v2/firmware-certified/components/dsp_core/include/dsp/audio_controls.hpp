// uses-cert: stamp-file GOLD 6459-93F6-DF8B-E504
/// @file
/// Volume, mute and source commands of the DSP program.
#pragma once

#include <cstdint>
#include <expected>

#include "dsp/adau_bus.hpp"
#include "dsp/audio_settings.hpp"
#include "dsp/core_probe_port.hpp"
#include "dsp/dsp_delay.hpp"
#include "dsp/dsp_error.hpp"
#include "dsp/safeload_writer.hpp"
#include "dsp/volume_ramp.hpp"

namespace dsp {

/// The ports of the audio controls. All of them must outlive the object that
/// uses them.
// uses-cert: stamp GOLD 4774-7166-F77D-1621
struct AudioPorts {
    /// Slave port of the chip.
    IAdauBus& bus;
    /// Waits for transfers and ramps.
    IDspDelay& delay;
    /// Says before each command whether the core runs.
    const ICoreProbe& probe;
};

/// Commands on the running program. Every command first asks whether the
/// core runs; if not, it gives CoreNotRunning and writes nothing. Only
/// setVolume can make the output louder than the user left it.
// uses-cert: stamp GOLD 8A36-9D58-6EDA-DB5F
class AudioControls {
public:
    /// Assumes a freshly downloaded program is not muted; the volume is
    /// never assumed, each ramp reads it from the chip.
    // uses-cert: stamp GOLD 1A59-E9B1-014D-9D1B
    explicit AudioControls(AudioPorts ports) noexcept
        : probe_(ports.probe),
          bus_(ports.bus),
          delay_(ports.delay),
          writer_(ports.bus, ports.delay),
          ramp_(writer_, ports.delay) {}

    /// Reads the volume the chip holds and ramps from there; see
    /// readMasterVolume and VolumeRamp::rampTo. A failed or implausible read
    /// is returned and nothing is written.
    std::expected<void, DspError> setVolume(double db);

    /// Turns the loudness correction on or off; see VolumeRamp::setLoudness.
    std::expected<void, DspError> setLoudness(LoudnessMode mode);

    /// Mutes the source. The mute stays until unmute().
    std::expected<void, DspError> mute();

    /// Closes the source and waits for its slew, without recording a mute:
    /// for a reset that would be heard, after which nothing is kept.
    std::expected<void, DspError> silence();

    /// Lets the source through again.
    std::expected<void, DspError> unmute();

    /// Mutes, switches the selector and unmutes, without a click. A mute
    /// asked with mute() is kept. After a bus error the source stays muted.
    std::expected<void, DspError> selectSource(SourceIndex source);

    /// Writes the selector index and the beep gate, and nothing else: the
    /// caller mutes around it. selectSource is the command that mutes by
    /// itself.
    std::expected<void, DspError> routeTo(SourceIndex source);

    /// What the chip holds now; see readAudioSettings. It writes nothing.
    [[nodiscard]] std::expected<AudioSettings, DspError> settings() const;

    /// Whether the user wants the source muted.
    // uses-cert: stamp GOLD FAC3-8DD7-35EB-50EF
    [[nodiscard]] MuteState muteWish() const noexcept
    {
        return muted_ ? MuteState::Muted : MuteState::Passing;
    }

    /// Volume of the last ramp; see VolumeRamp::volumeDb.
    // uses-cert: stamp GOLD 9B07-275E-3D0C-B753
    [[nodiscard]] double volumeDb() const noexcept { return ramp_.volumeDb(); }

private:
    std::expected<void, DspError> switchMuted(SourceIndex source);

    const ICoreProbe& probe_;
    IAdauBus& bus_;
    IDspDelay& delay_;
    SafeloadWriter writer_;
    VolumeRamp ramp_;
    bool muted_ = false;
};

}  // namespace dsp
