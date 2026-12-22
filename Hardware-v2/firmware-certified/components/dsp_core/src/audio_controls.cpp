// uses-cert: stamp-file GOLD 348E-A40E-C872-A0BC
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 5563-E93B-54FF-CC3A
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 6A71-5D70-1ECD-2684
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(probe_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD E364-DEFB-765B-2FB8
std::expected<void, DspError> AudioControls::silence()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
        })
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD 54DA-5E15-4AD9-7747
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 5F2B-F48A-7F85-7742
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD 85E6-F197-04B4-E32E
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return writeIndex(source); });
}

// uses-cert: stamp GOLD CE90-5A28-08A3-B0CA
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning(probe_).and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD 33F1-81E5-D8F6-987B
std::expected<void, DspError> AudioControls::writeIndex(SourceIndex source)
{
    return writer_.writeWord(
        kCellSourceSelectIndex, static_cast<std::int32_t>(source));
}

// uses-cert: stamp GOLD 8DCA-BE51-8D18-A337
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
