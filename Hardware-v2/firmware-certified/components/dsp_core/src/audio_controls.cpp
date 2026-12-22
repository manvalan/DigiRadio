// uses-cert: stamp-file GOLD 7038-A292-D478-DB6F
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 3464-0F9C-AE48-03F3
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 9E3D-F341-0967-51A0
std::expected<void, DspError> AudioControls::setLoudness(LoudnessMode mode)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, mode](const ChannelLevels& held) {
            return ramp_.setLoudness(mode, held);
        });
}

// uses-cert: stamp GOLD A7D8-8284-570D-6F0C
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(probe_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD 3F23-B1FE-3181-2395
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 7F9A-8CC1-B838-A74E
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD 3EDF-C643-7042-2737
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return writeIndex(source); });
}

// uses-cert: stamp GOLD 38C9-9529-425A-547D
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning(probe_).and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD F84E-43C4-8046-B5A1
std::expected<void, DspError> AudioControls::writeIndex(SourceIndex source)
{
    return writer_.writeWord(
        kCellSourceSelectIndex, static_cast<std::int32_t>(source));
}

// uses-cert: stamp GOLD A498-4F10-1A2D-421C
std::expected<void, DspError> AudioControls::switchMuted(SourceIndex source)
{
    const auto switched =
        writer_.writeStereo(kSourceMuteCells, kMuteClosed)
            .and_then([this, source] {
                delay_.waitMs(kSourceMuteSlewMs);
                return writeIndex(source);
            });
    if (!switched || muted_) {
        return switched;
    }
    return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
}

}  // namespace dsp
