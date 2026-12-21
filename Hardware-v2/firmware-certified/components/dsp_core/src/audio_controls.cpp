// uses-cert: stamp-file GOLD 5ED6-5702-151D-7A61
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD 2B11-795C-8408-55D8
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning()
        .and_then([this] { return readMasterVolume(bus_); })
        .and_then([this, db](const ChannelLevels& from) {
            return ramp_.rampTo(from, db);
        });
}

// uses-cert: stamp GOLD 99F0-DEF4-C2A6-946C
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning().and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD E997-057B-C45D-106A
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning()
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 01C4-C4B8-0567-3468
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning().and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD 1A07-643D-5F97-0BD3
std::expected<void, DspError> AudioControls::requireRunning() const
{
    if (!runState_.running()) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

// uses-cert: stamp GOLD 5C5D-603F-A950-315E
std::expected<void, DspError> AudioControls::switchMuted(SourceIndex source)
{
    const auto switched =
        writer_.writeStereo(kSourceMuteCells, kMuteClosed)
            .and_then([this, source] {
                delay_.waitMs(kSourceMuteSlewMs);
                return writer_.writeWord(kCellSourceSelectIndex,
                                         static_cast<std::int32_t>(source));
            });
    if (!switched || muted_) {
        return switched;
    }
    return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
}

}  // namespace dsp
