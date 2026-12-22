// uses-cert: stamp-file GOLD 5870-E9F4-80B0-87ED
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 93FE-2F52-6850-1E00
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(runState_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD A6DB-9D48-D555-5D4B
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(runState_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD C2EC-C3B4-3666-5918
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(runState_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 63AA-5844-050E-55FB
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning(runState_).and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD BB94-8ECA-A247-7CEB
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning(runState_).and_then(
        [this, source] { return writeIndex(source); });
}

// uses-cert: stamp GOLD D1FE-DC5E-DA00-8B39
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning(runState_).and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD 1312-91C9-9473-0110
std::expected<void, DspError> AudioControls::writeIndex(SourceIndex source)
{
    return writer_.writeWord(
        kCellSourceSelectIndex, static_cast<std::int32_t>(source));
}

// uses-cert: stamp GOLD 838A-16F2-F534-BB63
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
