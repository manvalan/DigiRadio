// uses-cert: stamp-file GOLD 9538-A07B-AAD6-433A
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 086B-9B92-5037-A70A
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning()
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 9B93-5C6C-BA37-22CD
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning().and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD 57B0-5A01-6544-FD29
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning()
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 3890-8EF2-BEEF-690F
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning().and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD 3F6F-9513-DCBE-54FF
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning().and_then(
        [this, source] { return writeIndex(source); });
}

// uses-cert: stamp GOLD E9C8-225B-D5B9-4DCC
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning().and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD 1189-54FF-C1D3-591F
std::expected<void, DspError> AudioControls::writeIndex(SourceIndex source)
{
    return writer_.writeWord(
        kCellSourceSelectIndex, static_cast<std::int32_t>(source));
}

// uses-cert: stamp GOLD 2ADF-F44B-5D02-EAFC
std::expected<void, DspError> AudioControls::requireRunning() const
{
    if (!probe_.check()) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

// uses-cert: stamp GOLD 9358-8495-391A-DFB1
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
