// uses-cert: stamp-file GOLD 7445-0BE2-3F42-CFC2
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

namespace {

/// Writes the index of the source selector.
// uses-cert: stamp GOLD 1B8A-E450-53D6-810F
std::expected<void, DspError> writeSelector(
    SafeloadWriter& writer, SourceIndex source)
{
    return writer.writeWord(
        kCellSourceSelectIndex, static_cast<std::int32_t>(source));
}

/// Routes a source and its beep gate. The beep is opened only after the
/// selector has moved to it and stopped before it leaves, so no tone is
/// heard over another source.
// uses-cert: stamp GOLD 1BEE-9C73-B965-D048
std::expected<void, DspError> writeRoute(
    SafeloadWriter& writer, SourceIndex source)
{
    if (source == SourceIndex::Beep) {
        return writeSelector(writer, source).and_then([&writer] {
            return writer.writeWord(v6::kCellBeepPressed, kBeepOn);
        });
    }
    return writer.writeWord(v6::kCellBeepPressed, kBeepOff)
        .and_then(
            [&writer, source] { return writeSelector(writer, source); });
}

}  // namespace

// uses-cert: stamp GOLD F361-C3B3-9746-DEFC
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 3222-A7DB-DDC0-013E
std::expected<void, DspError> AudioControls::setLoudness(LoudnessMode mode)
{
    return requireRunning(probe_)
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, mode](const ChannelLevels& held) {
            return ramp_.setLoudness(mode, held);
        });
}

// uses-cert: stamp GOLD 5759-04E9-CE25-84D9
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning(probe_).and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD 3E06-4F92-B9C7-45B7
std::expected<void, DspError> AudioControls::silence()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
        })
        .transform([this] { delay_.waitMs(kSourceMuteSlewMs); });
}

// uses-cert: stamp GOLD 9DAF-E8E2-3364-2895
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning(probe_)
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD AC66-4E37-A349-3E26
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD CC03-52A4-E2D5-798D
std::expected<void, DspError> AudioControls::routeTo(SourceIndex source)
{
    return requireRunning(probe_).and_then(
        [this, source] { return writeRoute(writer_, source); });
}

// uses-cert: stamp GOLD C2C4-7876-C57D-0582
std::expected<AudioSettings, DspError> AudioControls::settings() const
{
    return requireRunning(probe_).and_then(
        [this] { return readAudioSettings(bus_); });
}

// uses-cert: stamp GOLD 56EC-1799-F4AA-7B49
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
