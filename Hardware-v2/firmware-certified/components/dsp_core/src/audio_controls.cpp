// uses-cert: stamp-file GOLD 9735-2D6B-2C88-FB3C
/// @file
/// Volume and mute commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 60E1-9E2F-B2AC-0A90
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 93BE-BBE5-1A79-AAA7
std::expected<void, DspError> AudioControls::setLoudness(LoudnessMode mode)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, mode](const ChannelLevels& held) {
            return ramp_.setLoudness(mode, held);
        });
}

// uses-cert: stamp GOLD 661E-238C-BD3A-5345
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(probe_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD 229A-C376-8B83-B9E9
std::expected<void, DspError> AudioControls::silence()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
        })
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD C2DD-FD91-748E-AD02
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 2208-E02A-F2B2-0CFD
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning(probe_).and_then(
        [this] { return readAudioSettings(bus_); });
}

}  // namespace dsp
