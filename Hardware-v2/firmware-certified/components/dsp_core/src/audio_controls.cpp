// uses-cert: stamp-file GOLD 3AF5-1CA9-B6AD-F088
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

/// Routes a source and its beep gate. The beep is opened only after the
/// selector has moved to it and stopped before it leaves, so no tone is
/// heard over another source.
// uses-cert: stamp GOLD E410-244D-84D3-1EE2
std::expected<void, DspError> writeRoute(
    SafeloadWriter& writer, SourceIndex source)
{
    if (source == SourceIndex::Beep) {
        return writeSelector(writer, source).and_then([&writer] {
            return writer.writeWord(kCellBeepPressed, kBeepOn);
        });
    }
    return writer.writeWord(kCellBeepPressed, kBeepOff)
        .and_then(
            [&writer, source] { return writeSelector(writer, source); });
}

}  // namespace

// uses-cert: stamp GOLD 1F73-4CEF-D9EB-B582
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 8770-A7C9-3224-7240
std::expected<void, DspError> AudioControls::setLoudness(LoudnessMode mode)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, mode](const ChannelLevels& held) {
            return ramp_.setLoudness(mode, held);
        });
}

// uses-cert: stamp GOLD E35B-8956-D2CD-2F29
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(probe_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD D7CB-62E3-41B5-E4D4
std::expected<void, DspError> AudioControls::silence()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
        })
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD 4C72-1C4D-A8B6-D426
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 8FBC-7778-8C2E-4DCB
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD CEA5-740D-AF1A-7F98
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return writeRoute(writer_, source); });
}

// uses-cert: stamp GOLD 110F-9050-0E52-E709
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning(probe_).and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD 61FB-EF2B-229D-2DE9
std::expected<void, DspError> AudioControls::switchMuted(SourceIndex source)
{
    const auto switched =
        writer_.writeStereo(kSourceMuteCells, kMuteClosed)
            .and_then([this, source] {
                delay_.waitMs(kSourceMuteSlewMs);
                return writeRoute(writer_, source);
            });
    if (!switched || muted_) {
        return switched;
    }
    return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
}

}  // namespace dsp
