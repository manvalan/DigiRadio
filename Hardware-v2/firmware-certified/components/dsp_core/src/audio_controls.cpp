// uses-cert: stamp-file GOLD A54B-B67A-82EC-B7B5
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 4598-81A4-9E33-8019
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning()
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 41F8-199C-8EE7-A7C9
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning().and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD AB8C-4AF6-9461-4DA6
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning()
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 6278-E502-CD13-0605
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning().and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD C73E-D567-6DBF-2F64
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning().and_then(
        [this, source] { return writeIndex(source); });
}

// uses-cert: stamp GOLD 2850-0938-2A32-104A
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning().and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD D308-608C-C1D6-3091
std::expected<void, DspError> AudioControls::writeIndex(SourceIndex source)
{
    return writer_.writeWord(
        kCellSourceSelectIndex, static_cast<std::int32_t>(source));
}

// uses-cert: stamp GOLD 8B4A-18B5-F039-2663
std::expected<void, DspError> AudioControls::requireRunning() const
{
    if (!runState_.running()) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

// uses-cert: stamp GOLD A1DA-A9B0-06CE-6655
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
