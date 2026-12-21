// uses-cert: stamp-file GOLD 426D-C101-0166-1381
/// @file
/// Volume, mute and source commands of the DSP program.

#include "dsp/audio_controls.hpp"

#include "dsp/audio_constants.hpp"

namespace dsp {

// uses-cert: stamp GOLD F973-1EB1-B6B1-4EBF
std::expected<void, DspError> AudioControls::setVolume(double db)
{
    return requireRunning().and_then(
        [this, db] { return ramp_.rampTo(db); });
}

// uses-cert: stamp GOLD 79C9-2273-7ED5-0DF9
std::expected<void, DspError> AudioControls::mute()
{
    return requireRunning().and_then([this] {
        // Remembered even if the write fails: the wish was silence.
        muted_ = true;
        return writer_.writeStereo(kSourceMuteCells, kMuteClosed);
    });
}

// uses-cert: stamp GOLD EDEC-16B9-1590-EF06
std::expected<void, DspError> AudioControls::unmute()
{
    return requireRunning()
        .and_then([this] {
            return writer_.writeStereo(kSourceMuteCells, kMuteOpen);
        })
        .transform([this] { muted_ = false; });
}

// uses-cert: stamp GOLD 4CE9-4F3F-5B54-E108
std::expected<void, DspError> AudioControls::selectSource(SourceIndex source)
{
    return requireRunning().and_then(
        [this, source] { return switchMuted(source); });
}

// uses-cert: stamp GOLD 64A2-8BD6-A342-16F7
std::expected<void, DspError> AudioControls::requireRunning() const
{
    if (!runState_.running()) {
        return std::unexpected(DspError::CoreNotRunning);
    }
    return {};
}

// uses-cert: stamp GOLD 47F2-FB69-7F59-8DDA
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
