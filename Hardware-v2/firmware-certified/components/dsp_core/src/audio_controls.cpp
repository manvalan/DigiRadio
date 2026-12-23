// uses-cert: stamp-file GOLD 2BCA-C9B0-D8CF-2372
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

namespace {

/// Writes the index of the source selector.
// uses-cert: stamp GOLD 51E1-1490-80E0-C97F
std::expected<void, DspError> writeSelector(
    SafeloadWriter& writer, SourceIndex source)
{
    return writer.writeWord(
        kCellSourceSelectIndex, static_cast<std::int32_t>(source));
}

}  // namespace

// uses-cert: stamp GOLD AA20-6C06-B78D-2ED9
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 305C-43E9-976C-B408
std::expected<void, DspError> AudioControls::setLoudness(LoudnessMode mode)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, mode](const ChannelLevels& held) {
            return ramp_.setLoudness(mode, held);
        });
}

// uses-cert: stamp GOLD 6729-CBF6-DB9D-71AE
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(probe_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD BAC9-2677-6AEB-A064
std::expected<void, DspError> AudioControls::silence()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
        })
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD 6BE7-1100-382F-37BB
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 2564-BAA2-AC93-9176
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD B083-5854-00F7-960F
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return writeSelector(writer_, source); });
}

// uses-cert: stamp GOLD 24C8-AE71-44CF-78D3
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning(probe_).and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD 4279-E56E-D186-AAD6
std::expected<void, DspError> AudioControls::switchMuted(SourceIndex source)
{
    const auto switched =
        writer_.writeStereo(kSourceMuteCells, kMuteClosed)
            .and_then([this, source] {
                delay_.waitMs(kSourceMuteSlewMs);
                return writeSelector(writer_, source);
            });
    if (muted_) {
        return switched;
    }
    const auto opened =
        writer_.writeStereo(kSourceMuteCells, kMuteOpen);
    // The failure of the switch is the one to tell.
    return switched ? opened : switched;
}

}  // namespace dsp
